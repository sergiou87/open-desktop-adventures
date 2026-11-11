// Origin: fn_00414b80, fn_00414c70, fn_00414c90, fn_00414d50
#include "PUZZLE.H"
#include <string.h>

namespace oda::yoda
{
Puzzle::Puzzle()
{
    type = flags = recordData = value = 0;
    secondId = id = -1;
}

Puzzle::~Puzzle() {}

void Puzzle::read(CFile *pFile)
{
    short textLength;
    DWORD unusedHeader = 0;
    char recordTag[5];
    char textBuffer[PUZZLE_TEXT_BUFFER_SIZE];

    pFile->Read(recordTag, sizeof recordTag - 1);
    recordTag[sizeof recordTag - 1] = 0;
    pFile->Read(&unusedHeader, sizeof unusedHeader);

    if (strcmp(recordTag, "IPUZ") == 0) {
        pFile->Read(&type, sizeof type);
        pFile->Read(&flags, sizeof flags);
        pFile->Read(&recordData, sizeof recordData);
        pFile->Read(&value, sizeof value);

        // The original does not bound these signed lengths to the buffer.
        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0) {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            requestText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0) {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            completionText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0) {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            objectiveText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0) {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            briefingText = textBuffer;
        }

        pFile->Read(&textLength, sizeof textLength);
        if (textLength > 0) {
            memset(textBuffer, 0, sizeof textBuffer);
            pFile->Read(textBuffer, textLength);
            extraText = textBuffer;
        }

        pFile->Read(&id, sizeof id);
        pFile->Read(&secondId, sizeof secondId);
    }
}
} // namespace oda::yoda
