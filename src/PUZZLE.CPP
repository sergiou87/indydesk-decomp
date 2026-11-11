#include "PUZZLE.H"
#include <string.h>

Puzzle::Puzzle()
{
    type = flags = value = 0;
    id = -1;
}

Puzzle::~Puzzle()
{
}

// IPUZ: 32-bit type/flags, a 16-bit value, five length-prefixed texts, then ID.
void Puzzle::read(CFile* pFile)
{
    int textLength;
    DWORD unusedHeader = 0;
    char recordTag[5];
    char textBuffer[PUZZLE_TEXT_BUFFER_SIZE];

    pFile->Read(recordTag, sizeof recordTag - 1);
    recordTag[sizeof recordTag - 1] = 0;
    pFile->Read(&unusedHeader, sizeof unusedHeader);

    if (strcmp(recordTag, "IPUZ") == 0)
    {
        pFile->Read(&type, sizeof type);
        pFile->Read(&flags, sizeof flags);
        pFile->Read(&value, sizeof value);

        // Original reader does not bound these signed lengths to the buffer.
        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0)
        {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            requestText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0)
        {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            completionText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0)
        {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            objectiveText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0)
        {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            briefingText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0)
        {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            extraText = textBuffer;
        }

        pFile->Read(&id, sizeof id);
    }
}
