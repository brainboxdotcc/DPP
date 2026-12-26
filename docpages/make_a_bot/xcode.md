\page build-a-bot-xcode Building a Discord Bot using Xcode (OSX)

\warning This tutorial expects you to have installed D++ via homebrew. If you haven't, please visit \ref install-brew.

To create a bot with Xcode, follow the steps below to create a *working skeleton project you can build upon*.

If you prefer a video tutorial, you can watch the video below! Otherwise, scroll past and keep reading!

## Video Tutorial

\htmlonly

<iframe width="560" height="315" src="https://www.youtube.com/embed/yvDqT77NOB8" title="YouTube video player" frameborder="0" allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture; web-share" referrerpolicy="strict-origin-when-cross-origin" allowfullscreen></iframe>

\endhtmlonly

## Text Tutorial

1. Make sure you have Xcode downloaded, along with the developer command tools (for AppleClang).
2. Clone the [template project](https://github.com/Jaskowicz1/mac-bot-template/). **Make sure you download the entire project and not just the .cpp file.**
3. Open Xcode, hit "Open Existing Project" or "File"->"Open", navigate to the template folder and open the .xcodeproj file. You can also double click the file in Finder.
4. Replace "add your token here" with your bot's token in the "main" file.
\image html xcode_token.png
5. Click the run button to compile and run your bot!
\image html xcode_run.png
6. Observe the output and watch your bot run! You may get warnings in this stage and that's okay!
\image html xcode_output.png

## Troubleshooting

- Stuck? You can find us on the [official Discord server](https://discord.gg/dpp) - ask away! We don't bite!
