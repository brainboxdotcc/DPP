# Security Policy

## Supported Versions

| Version | Supported          |
| ------- | ------------------ |
| 10.1.x  | ✅ Feature release |
| 10.0.x  | ⛔ Deprecated      |
| 9.0.x   | ⛔ Deprecated      |
| 1.0.x   | ⛔ Deprecated      |

## Reporting a Vulnerability

Please report security vulnerabilities using [GitHub's private vulnerability reporting feature](https://github.com/brainboxdotcc/DPP/security/advisories/new).

This creates a confidential report that is only visible to the repository maintainers and allows us to coordinate a fix before public disclosure.

If you are unable to use GitHub's private reporting feature, you may instead contact the development team confidentially via Discord by sending a direct message to `@brain` in the [DPP server](https://discord.gg/dpp)

We aim to investigate and remediate reported vulnerabilities within 30 days where possible. Once a fix has been released in a supported version, the vulnerability will be disclosed publicly.

## Reporting Requirements

Security reports must describe a genuine security vulnerability, not merely a software defect. A crash, data race, sanitizer warning or failed unit test does not automatically constitute a security vulnerability.

Reports claiming remote exploitability must demonstrate that the issue can be triggered by an external user through Discord's API or gateway during normal operation of a bot using DPP. Synthetic event injection, direct manipulation of internal library objects and locally constructed stress tests are not sufficient evidence of remote exploitability on their own.

Reports must include clear reproduction steps, the affected versions, the expected security impact and sufficient evidence for maintainers to independently verify the findings. Please report ordinary bugs through GitHub Issues instead.

AI-assisted research is permitted, but reports must be independently reviewed and understood by a human before submission. We do not accept bulk, automated or unverified AI-generated vulnerability reports. The use of AI does not transfer responsibility for validating findings to the maintainers.

Please allow maintainers sufficient time to investigate existing reports before submitting further findings, except where there is evidence of an immediate and serious security risk.

Submission of a report does not guarantee acceptance as a security advisory, CVE assignment, adoption of a proposed patch or remediation within a particular timeframe. Maintainers reserve the right to reject reports that do not meet these requirements.
