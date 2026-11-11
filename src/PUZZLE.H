#ifndef PUZZLE_H
#define PUZZLE_H

#include <afxwin.h>
#include "GAMESIZE.H"

// Puzzle record ("IPUZ"), including five distinct text fields. Keep these
// separate: callers select individual strings, not one shared text buffer.
class Puzzle : public CObject {
public:
    unsigned long type;
    unsigned long flags;
    int id;
    int value;
    CString requestText;
    CString completionText;
    CString objectiveText;
    CString briefingText;
    CString extraText;       // Fifth file text; no recovered runtime selection.

    Puzzle();
    ~Puzzle();
    void read(CFile* file);
};

// Serialized Puzzle::type values, distinct from zone kinds and selector modes.
#define PUZZLE_TYPE_USE      0UL
#define PUZZLE_TYPE_TRADE    1UL
#define PUZZLE_TYPE_GOAL     2UL
#define PUZZLE_TYPE_FINAL    3UL

#endif
