# sokoban-cpp

[![CodeFactor](https://www.codefactor.io/repository/github/shenmian/sokoban-cpp/badge)](https://www.codefactor.io/repository/github/shenmian/sokoban-cpp)

A simple sokoban, using [SFML] framework.  

<p align="center"><img src="docs/screenshot.png" width=70%></p>

## Features

- Mouse control: move character, select & drop crates.
- Undo/undo all.
- Automatically save and restore session.
- Autosave best solutions.
- Save opened levels.
- Show dead crates: freeze deadlocks detection.
- Rotate level map.
- Resize map to fit window.

## Keymap

| Key                                                                                                                                                                            | Action                            |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------- |
| <kbd>W</kbd>/<kbd>A</kbd>/<kbd>S</kbd>/<kbd>D</kbd><br/><kbd>Up</kbd>/<kbd>Down</kbd>/<kbd>Left</kbd>/<kbd>Right</kbd><br/><kbd>H</kbd>/<kbd>J</kbd>/<kbd>K</kbd>/<kbd>L</kbd> | Move the character                |
| <kbd>Esc</kbd>                                                                                                                                                                 | Reload current level              |
| <kbd>BackSpace</kbd>                                                                                                                                                           | Single step undo                  |
| <kbd>R</kbd>                                                                                                                                                                   | Rotate map clockwise              |
| <kbd>-</kbd>/<kbd>=</kbd>                                                                                                                                                      | Switch to the previous/next level |
| <kbd>P</kbd>                                                                                                                                                                   | Replay solution                   |
| <kbd>Ctrl</kbd> + <kbd>I</kbd>                                                                                                                                                 | Switch instant move               |
| <kbd>Ctrl</kbd> + <kbd>V</kbd>                                                                                                                                                 | Import level from clipboard       |

## Assets

| Name            | Author          | License           |
| --------------- | --------------- | ----------------- |
| [Sokoban]       | [Kenney]        | [CC0]             |
| [Sound Effects] | [sinneschlösen] | [Pixabay License] |

[SFML]: https://github.com/SFML/SFML
[Sokoban]: https://www.kenney.nl/assets/sokoban
[Sound Effects]: https://pixabay.com/sound-effects/?utm_source=link-attribution&amp;utm_medium=referral&amp;utm_campaign=music&amp;utm_content=6297
[Kenney]: https://kenney.nl/
[sinneschlösen]: https://pixabay.com/users/sinneschlösen-1888724/?utm_source=link-attribution&amp;utm_medium=referral&amp;utm_campaign=music&amp;utm_content=117362
[CC0]: https://creativecommons.org/publicdomain/zero/1.0/legalcode
[Pixabay License]: https://pixabay.com/service/license/
