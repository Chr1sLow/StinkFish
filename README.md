# StinkFish

![StinkFish](https://www.publicdomainpictures.net/pictures/190000/velka/stinky-fish.jpg)

## About the project

The stinky variant of StockFish. **StinkFish** is a **free UCI chess engine**. It has an ELO of around 1600-1800. There is no GUI for this chess engine but can be ran on an external GUI such as [Winboard or XBoard](https://www.gnu.org/software/xboard/).

This engine was inspired by Vice made by [BluefeverSoftware](https://www.youtube.com/channel/UCFkfibjxPzrP0e2WIa8aJCg).
## Features

- Bitboard representation
- Magic Bitboard to calculate sliding piece squares
- Precomputed attack maps for all pieces
- Alpha-Beta Pruning
- Null Move Pruning
- Quiescence Search
- Principle Variation Table
- Tranasposition Table
- Opening book
- Time management based on board context




## Installation

1. Clone the repo

```bash
https://github.com/Chr1sLow/StinkFish
```
2. Execute MakeFile

```bash
make
```
## Usage
1. Compile and run the executable.
2. Comment out **DEBUG** in **defs.h** to turn on/off debug mode when editing
```
#define DEBUG
```

## Contributing
Contributions are what make the open source community such an amazing place to learn, inspire, and create. Any contributions you make are greatly appreciated.

If you have a suggestion that would make this better, please fork the repo and create a pull request. You can also simply open an issue with the tag "enhancement". Don't forget to give the project a star! Thanks again!

1. Fork the Project
2. Create your Feature Branch (git checkout -b feature/AmazingFeature)
3. Commit your Changes (git commit -m 'Add some AmazingFeature')
4. Push to the Branch (git push origin feature/AmazingFeature)
5. Open a Pull Request
