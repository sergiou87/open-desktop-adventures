// Origin: fn_004282b0, fn_00428370, fn_00428390, fn_00428480, fn_004286c0, fn_00428720, fn_00428740, fn_00428790, fn_004287e0, fn_00428860, fn_00428880, fn_004288f0
#include "ZACTION.H"
#include "RESOURCE.H"

// Each command takes its own CString copy of this shared scratch space.
#if _SPANISH
// Spanish leaves 0x801 bytes: 2048-byte text plus its terminator.
char commandTextBuffer[ACTION_TEXT_BUFFER_SIZE];
#else
// English's buffer-to-App interval is 0x800; retain its unbounded terminator write.
char commandTextBuffer[ACTION_TEXT_BUFFER_SIZE];
#endif

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts ZoneAction at cumulative phase +2 (recorded whole-TU path sweep).
// Never referenced, emits no code or storage.
extern int symbolPhaseZoneAction000, symbolPhaseZoneAction001;

#if !_SPANISH
extern int symbolPhaseMs3restoreCityCells126, symbolPhaseMs3restoreCityCells127, symbolPhaseMs3restoreCityCells128, symbolPhaseMs3restoreCityCells129,
    symbolPhaseMs3restoreCityCells130;

#endif
#if _SPANISH
extern int symbolPhaseStart098, symbolPhaseStart099, symbolPhaseStart100, symbolPhaseStart101,
    symbolPhaseStart102;

#endif
ZoneAction::ZoneAction()
{
    state = 0;
    conditions.SetSize(0, 1);
    commands.SetSize(0, 1);
}

ZoneAction::~ZoneAction()
{
    int count = conditions.GetSize();
    int index;
    for (index = 0; index < count; index++)
        delete conditions[index];
    conditions.RemoveAll();
    count = commands.GetSize();
    for (index = 0; index < count; index++)
        delete commands[index];
    commands.RemoveAll();
}

void ZoneAction::read(CFile* file)
{
    char chunkTag[5];
    DWORD chunkSize;
    short conditionCount;
    short commandCount;
    int conditionIndex;
    int commandIndex;

    file->Read(chunkTag, 4);
    file->Read(&chunkSize, sizeof(chunkSize));

    file->Read(&conditionCount, sizeof(conditionCount));
    if (conditionCount > 0)
        conditions.SetSize(conditionCount, 1);
    for (conditionIndex = 0; conditionIndex < conditionCount; conditionIndex++)
    {
        ActionCondition* condition;
        TRY
        {
            condition = new ActionCondition;
        }
        CATCH_ALL(e)
        {
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        if (condition != NULL)
        {
            conditions[conditionIndex] = condition;
            condition->read(file);
        }
    }

    file->Read(&commandCount, sizeof(commandCount));
    if (commandCount > 0)
        commands.SetSize(commandCount, 1);
    for (commandIndex = 0; commandIndex < commandCount; commandIndex++)
    {
        ActionCommand* command;
        TRY
        {
            command = new ActionCommand;
        }
        CATCH_ALL(e)
        {
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        if (command != NULL)
        {
            commands[commandIndex] = command;
            command->read(file);
        }
    }

    state = 0;
}

ActionCondition::ActionCondition()
{
    opcode = ZCOND_FIRST_ENTER;
}

ActionCondition::~ActionCondition()
{
}

void ActionCondition::read(CFile* file)
{
    // The seventh serialized word is consumed but not retained.
    short instructionWords[ACTION_CONDITION_WORDS];

    file->Read(instructionWords, sizeof(instructionWords));
    opcode = instructionWords[0];
    operands[0] = instructionWords[1];
    operands[1] = instructionWords[2];
    operands[2] = instructionWords[3];
    operands[3] = instructionWords[4];
    operands[4] = instructionWords[5];
}

ActionCommand::ActionCommand()
{
    opcode = ZCMD_SET_TILE;
}

ActionCommand::~ActionCommand()
{
}

void ActionCommand::read(CFile* file)
{
    short instructionWords[ACTION_COMMAND_WORDS];
    short textLength;

    file->Read(instructionWords, sizeof(instructionWords));
    opcode = instructionWords[0];
    operands[0] = instructionWords[1];
    operands[1] = instructionWords[2];
    operands[2] = instructionWords[3];
    operands[3] = instructionWords[4];
    operands[4] = instructionWords[5];
    file->Read(&textLength, sizeof(textLength));
    if (textLength > 0)
    {
        // The original has no length bound and leaves text alone otherwise.
        file->Read(commandTextBuffer, textLength);
        commandTextBuffer[textLength] = 0;
        text = commandTextBuffer;
    }
}
