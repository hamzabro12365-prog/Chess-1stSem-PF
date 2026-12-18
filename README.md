# Chess-1stSem-PF
I built this Chess game in C++ over 2 to 3 weeks during my first semester of Programming Fundamentals. Even though it runs in a console window, I wanted it to feel like a real game rather than a plain text program. Using the provided functions gotoRowCol, color, hideConsoleCursor, and getRowColbyLeftClick, I turned the terminal into a clickable interface. Instead of typing coordinates, players just click a piece and click where they want to move. It opens with a colorful custom title screen and has a bright board with clickable buttons on the side.

To make the game look nicer, I avoided printing single letters for the pieces. I wrote my own line drawing functions to draw shapes for every piece using block characters, along with larger pieces on the setup screen. Whenever a piece moves, the program only redraws the squares that changed, which keeps the screen smooth without flashing. It also highlights valid moves, threatened pieces, and kings in check. Behind the scenes, the code handles all standard chess rules, including castling, en passant, pawn promotion, stalemate, and checkmate, while using function pointers to keep each piece's movement logic organized.

The game includes three modes: local 1v1, a custom AI I wrote myself, and Stockfish for testing. My AI checks every legal move, scores captures by piece value, gives bonus points for putting the opponent in check, and picks randomly between tied moves so games stay fresh. I also added separate save and load files for 1v1 and AI matches, plus undo and next move buttons so players can step back or replay their last turn.
## Screenshots
![Screenshot 1](media/screenshot1.jpeg)
![Screenshot 2](media/screenshot2.jpeg)

## Gameplay Videos
- [Watch gameplay 1](media/gameplay1.mp4)
- [Watch gameplay 2](media/gameplay2.mp4)
