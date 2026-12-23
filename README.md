# DnZ Prodex AutoTune

Custom JUCE-based VST3 vocal pitch correction plugin with the DnZ Prodex black/green interface.

## Initial features
- Key selection (C through B) and Major/Minor scale
- Pitch correction amount, retune speed, humanize, tracking, formant, detune and wet/dry mix controls
- Monophonic autocorrelation pitch analysis and real-time pitch shifting
- VST3 build through GitHub Actions on Windows

## Build
GitHub Actions builds the VST3 automatically on pushes to `main` or via **Actions → Build DnZ Prodex AutoTune VST3 → Run workflow**. Download the generated ZIP from the workflow's Artifacts section.

## Notes
This is the first development version. The pitch detector and correction engine are a basic monophonic prototype; production-quality tuning, low-latency tracking, true formant preservation, and a fully functional graphical note-editing mode require further DSP development and testing.
