#pragma once
// Starting decks. A shape is a list of {x, y} squares; y grows downward.
// Keep every square touching another one by a side.
#include "piece.cpp"

using Shape = std::vector<Cell>;

// the 7 classic tetrominoes
inline const std::vector<Shape> CLASSIC_DECK = {
    { {0,0}, {1,0}, {2,0}, {3,0} },               // I
    { {0,0}, {1,0}, {0,1}, {1,1} },               // O
    { {0,0}, {1,0}, {2,0}, {1,1} },               // T
    { {1,0}, {2,0}, {0,1}, {1,1} },               // S
    { {0,0}, {1,0}, {1,1}, {2,1} },               // Z
    { {0,0}, {0,1}, {1,1}, {2,1} },               // J
    { {2,0}, {0,1}, {1,1}, {2,1} },               // L
    { {0,0}, {1,0}, {2,0}, {1,1} },               // T
};

// odd sizes, 1 to 5 squares
inline const std::vector<Shape> FUNKY_DECK = {
    { {0,0} },                                    // dot
    { {0,0}, {1,0} },                             // domino
    { {0,0}, {0,1}, {1,1} },                      // corner
    { {1,0}, {0,1}, {1,1}, {2,1}, {1,2} },        // plus
    { {0,0}, {2,0}, {0,1}, {1,1}, {2,1} },        // U
    { {0,0}, {0,1}, {1,1}, {1,2}, {2,2} },        // stairs
    { {0,0}, {0,1}, {0,2}, {1,2}, {2,2} },        // big corner
    { {0,0}, {1,0}, {0,1}, {1,1}, {0,2} },        // P
};

// addons you own at the start (temporary, for testing the lab)
inline const std::vector<Shape> STARTING_ADDONS = {
    { {0,0} },
    { {0,0} },
    { {0,0}, {1,0} },
    { {0,0}, {0,1}, {1,1} },
};
