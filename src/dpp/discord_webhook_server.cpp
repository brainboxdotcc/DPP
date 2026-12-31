/************************************************************************************
 *
 * D++, A Lightweight C++ library for Discord
 *
 * SPDX-License-Identifier: Apache-2.0
 * Copyright 2021 Craig Edwards and D++ contributors
 * (https://github.com/brainboxdotcc/DPP/graphs/contributors)
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 ************************************************************************************/
#include <dpp/discord_webhook_server.h>
#include <dpp/signature_verifier.h>
#include <dpp/discordevents.h>
#include <dpp/dispatcher.h>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace dpp {

namespace {

constexpr std::chrono::seconds interaction_timestamp_window{300};

struct cached_interaction_response {
	std::chrono::steady_clock::time_point expires_at;
	std::shared_future<std::string> response;
};

std::mutex interaction_response_cache_mutex;
std::unordered_map<std::string, cached_interaction_response> interaction_response_cache;

/**
 * Check a signed timestamp is inside the window. If it is, cache_lifetime is set to how long
 * a reply must be remembered so that the same request can't run again while still fresh.
 */
bool is_fresh_timestamp(const std::string& timestamp, std::chrono::seconds& cache_lifetime) {
	uint64_t request_time = 0;
	auto [end, error] = std::from_chars(timestamp.data(), timestamp.data() + timestamp.size(), request_time);
	if (error != std::errc{} || end != timestamp.data() + timestamp.size()) {
		return false;
	}

	const auto now = std::chrono::duration_cast<std::chrono::seconds>(
		std::chrono::system_clock::now().time_since_epoch()
	).count();
	if (now < 0) {
		return false;
	}

	const auto current_time = static_cast<uint64_t>(now);
	const auto allowed_skew = static_cast<uint64_t>(interaction_timestamp_window.count());
	const bool fresh = request_time > current_time
		? request_time - current_time <= allowed_skew
		: current_time - request_time <= allowed_skew;
	if (fresh) {
		cache_lifetime = std::chrono::seconds(static_cast<int64_t>(request_time + allowed_skew + 1 - current_time));
	}
	return fresh;
}

void prune_interaction_response_cache(std::chrono::steady_clock::time_point now) {
	for (auto it = interaction_response_cache.begin(); it != interaction_response_cache.end();) {
		if (it->second.expires_at <= now &&
			it->second.response.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
			it = interaction_response_cache.erase(it);
		} else {
			++it;
		}
	}
}

void forget_interaction(const std::string& cache_key) {
	std::lock_guard<std::mutex> lock(interaction_response_cache_mutex);
	interaction_response_cache.erase(cache_key);
}

}

discord_webhook_server::discord_webhook_server(cluster* owner, const std::string& discord_public_key, const std::string_view address, uint16_t port, const std::string& ssl_private_key, const std::string& ssl_public_key)
 : http_server(owner, address, port, [this](http_server_request* request) { handle_request(request); }, ssl_private_key, ssl_public_key), public_key_hex(discord_public_key)
{
}

void discord_webhook_server::handle_request(http_server_request* request) {
	std::string signature = request->get_header("X-Signature-Ed25519");
	std::string timestamp = request->get_header("X-Signature-Timestamp");
	if (signature.empty() || timestamp.empty()) {
		request->set_status(401).set_response_header("Content-Type", "text/plain").set_response_body("Unsigned requests are not allowed");
		return;
	}
	if (!verifier.verify_signature(timestamp, request->get_request_body(), signature, public_key_hex)) {
		request->set_status(401).set_response_header("Content-Type", "text/plain").set_response_body("Access denied");
		return;
	}
	std::chrono::seconds cache_lifetime{0};
	if (!is_fresh_timestamp(timestamp, cache_lifetime)) {
		request->set_status(401).set_response_header("Content-Type", "text/plain").set_response_body("Access denied");
		return;
	}

	json j = json::parse(request->get_request_body());
	if (!j.is_object() || !j.contains("id") || !j["id"].is_string()) {
		request->set_status(400).set_response_header("Content-Type", "text/plain").set_response_body("Invalid interaction");
		return;
	}

	const auto& interaction_id = j["id"].get_ref<const std::string&>();
	uint64_t parsed_interaction_id = 0;
	auto [end, error] = std::from_chars(interaction_id.data(), interaction_id.data() + interaction_id.size(), parsed_interaction_id);
	if (error != std::errc{} || end != interaction_id.data() + interaction_id.size() || parsed_interaction_id == 0) {
		request->set_status(400).set_response_header("Content-Type", "text/plain").set_response_body("Invalid interaction");
		return;
	}

	const std::string cache_key = public_key_hex + ":" + std::to_string(parsed_interaction_id);
	std::shared_future<std::string> response;
	std::shared_ptr<std::promise<std::string>> pending_response;
	{
		std::lock_guard<std::mutex> lock(interaction_response_cache_mutex);
		const auto now = std::chrono::steady_clock::now();
		prune_interaction_response_cache(now);

		auto cached = interaction_response_cache.find(cache_key);
		if (cached != interaction_response_cache.end()) {
			response = cached->second.response;
		} else {
			pending_response = std::make_shared<std::promise<std::string>>();
			response = pending_response->get_future().share();
			interaction_response_cache.emplace(cache_key, cached_interaction_response{
				now + cache_lifetime,
				response
			});
		}
	}

	if (!pending_response) {
		if (response.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
			request->set_status(503).set_response_header("Retry-After", "1")
				.set_response_header("Content-Type", "text/plain").set_response_body("Interaction is already being processed");
			return;
		}
		try {
			const std::string reply_body = response.get();
			request->set_status(200).set_response_header("Content-Type", "application/json")
				.set_response_body(reply_body);
		} catch (const std::future_error&) {
			/* The first attempt never replied. Forget it, so that the next retry runs again. */
			forget_interaction(cache_key);
			request->set_status(503).set_response_header("Retry-After", "1")
				.set_response_header("Content-Type", "text/plain").set_response_body("Interaction was not answered");
		}
		return;
	}

	request->defer_response();
	std::weak_ptr<http_server_request> pending = request->shared_from_this();
	try {
		events::internal_handle_interaction_async(creator, 0, j, request->get_request_body(), true, [pending, pending_response](const std::string& reply_body) {
			/* Cached even if the connection has gone, so that a retry gets the same answer */
			pending_response->set_value(reply_body);
			if (auto connection = pending.lock()) {
				connection->set_status(200).set_response_header("Content-Type", "application/json").set_response_body(reply_body);
				return connection->send_response();
			}
			return false;
		});
	} catch (...) {
		/* Failures are not cached, so a retry runs the handler again. A reply sent before the throw is kept. */
		if (response.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
			forget_interaction(cache_key);
		}
		/* Not deferred any more: nothing else will answer this request */
		request->set_status(500).set_response_header("Content-Type", "text/plain").set_response_body("Internal error");
		request->send_response();
		throw;
	}
}

}
