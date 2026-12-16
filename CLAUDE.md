# Working notes for this repository

## Spelling
Use **US English** everywhere: UI text, parameter names, comments, docs, release notes and commit messages
(color, center, behavior, normalize, gray, ...).

Exceptions that must stay as they are:
- JUCE API names and generated paths (`setColour`, `juce::Colours`, `getCentre`, `Justification::centred`,
  `NormalisableRange`, `ScopedJuceInitialiser_GUI`, `*_artefacts/` build folders).
- Saved parameter ID strings (`"centre"`, `"noiseColour"`), which existing projects and automation depend on.
  The C++ constants that hold them use US names (`ID::center`, `ID::noiseColor`).
