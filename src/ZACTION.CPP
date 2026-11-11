#include "ZACTION.H"
#include "RESOURCE.H"

// Shared command-text scratch space; each command takes its own CString copy.
char __near commandTextBuffer[ACTION_TEXT_BUFFER_SIZE];

ZoneAction::ZoneAction()
{
    state = 0;
    conditions.SetSize(0, 1);
    commands.SetSize(0, 1);
}

ZoneAction::~ZoneAction()
{
    int count = conditions.GetSize();
    for (int index = 0; index < count; index++)
        delete conditions[index];
    conditions.RemoveAll();
    count = commands.GetSize();
    for (index = 0; index < count; index++)
        delete commands[index];
    commands.RemoveAll();
}

// Chunk header, signed-word condition count/records, then command count/records.
// The tag and chunk size are consumed but not checked.
void ZoneAction::read(CFile* file)
{
    char chunkTag[5];
    DWORD chunkSize;
    int conditionCount;
    int commandCount;
    int index;

    file->Read(chunkTag, 4);
    file->Read(&chunkSize, sizeof(chunkSize));

    file->Read(&conditionCount, sizeof(conditionCount));
    if (conditionCount > 0)
        conditions.SetSize(conditionCount, 1);
    for (index = 0; index < conditionCount; index++)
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
            conditions[index] = condition;
            condition->read(file);
        }
    }

    file->Read(&commandCount, sizeof(commandCount));
    if (commandCount > 0)
        commands.SetSize(commandCount, 1);
    for (index = 0; index < commandCount; index++)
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
            commands[index] = command;
            command->read(file);
        }
    }

    state = 0;
}

ActionCondition::ActionCondition()
{
    opcode = ZCOND_CLICK_TILE;
}

ActionCondition::~ActionCondition()
{
}

void ActionCondition::read(CFile* file)
{
    // Seven words on disk; only the opcode and five operands are retained.
    int instructionWords[ACTION_CONDITION_WORDS];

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
    int instructionWords[ACTION_COMMAND_WORDS];
    int textLength;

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
        // Original reader has no length bound; nonpositive lengths leave text alone.
        file->Read(commandTextBuffer, textLength);
        commandTextBuffer[textLength] = 0;
        text = commandTextBuffer;
    }
}
