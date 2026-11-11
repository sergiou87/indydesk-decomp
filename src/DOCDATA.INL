// Game-data chunk dispatch, collection readers, and MFC document loading.
// Included by DESKDOC.CPP in translation-unit order.

#include "RESOURCE.H"
#include "GAME.H"
#include "DESKDOC.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

// Append CHAR records until a negative ID, then cache the first animation.
int CDeskcppDoc::readAnimations(CFile *file)
{
    int done = 0;
    int animationId;
    ActorAnimation *loadedAnimation;

    do
    {
        file->Read(&animationId, sizeof(animationId));
        if (animationId < 0)
            done++;
        else
        {
            TRY
            {
                loadedAnimation = new ActorAnimation;
            }
            CATCH_ALL(e)
            {
                THROW_LAST();
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                AfxAbort();
            }
            END_CATCH_ALL
            if (loadedAnimation == NULL)
                return 0;
            animations.Add(loadedAnimation);
            loadedAnimation->read(file);
        }
    } while (!done);
    if (animations[0] != NULL)
        actorAnim = (ActorAnimation *)animations[0];
    return 1;
}

#include <string.h>
#include "DESKDOC.H"
#include "ENTITYVW.H"
#include "WORLD.H"
#include "RUNTIME.H"
#include "WAITDLG.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

#pragma intrinsic(strcmp)

// Rebuild the zone list from four-character-tag/DWORD-size game-data chunks.
// VERS uses the size field as version 0x200; unknown chunks are skipped.
int CDeskcppDoc::loadZoneData()
{
    int result = 1;
    int done;
    char chunkTag[6];
    long chunkSize;
    MSG msg;
    int zoneCount = zones.GetSize();
    for (int zoneIndex = 0; zoneIndex < zoneCount; zoneIndex++)
    {
        CObject *zone = zones[zoneIndex];
        delete zone;
    }
    zones.RemoveAll();

    CString dataPath;
    CDeskcppApp *app = (CDeskcppApp *)AfxGetApp();
    dataPath = app->m_strDataPath;
    CFile *file = new CFile;
    BOOL opened = file->Open(dataPath, CFile::modeRead | CFile::typeBinary);
    if (!opened)
    {
        delete file;
        mode = GAME_MODE_FATAL_ERROR;
        return 0;
    }
    AfxGetApp()->DoWaitCursor(1);
    file->Seek(0L, CFile::begin);

    done = 0;
    while (!done)
    {
        PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
        TRY
        {
            file->Read(chunkTag, 4);
            chunkTag[4] = 0;
            file->Read(&chunkSize, sizeof(chunkSize));
        }
        CATCH(CFileException, e)
        {
            result = 0;
            done++;
        }
        END_CATCH

        if (!done)
        {
            if (strcmp(chunkTag, "VERS") == 0)
            {
                if (chunkSize != GAME_DATA_VERSION)
                {
                    AfxMessageBox(IDS_MSG_DATA_FILE_VERSION_ERROR);
                    done++;
                }
            }
            else if (strcmp(chunkTag, "ZONE") == 0)
            {
                result = readZones(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAUX") == 0)
            {
                result = readZoneEntitiesAndItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX2") == 0)
            {
                result = readZoneRewardItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX3") == 0)
            {
                result = readZoneTriggerItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "HTSP") == 0)
            {
                result = readHotspots(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ACTN") == 0)
            {
                result = readActions(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ENDF") == 0)
                done++;
            else
            {
                long offset = chunkSize;
                file->Seek(offset, CFile::current);
            }
        }
    }

    delete file;
    return result;
}

// Read all game-data collections behind a wait box, then build the first world.
int CDeskcppDoc::loadGameData()
{
    int result = 1;
    int done;
    char chunkTag[6];
    long chunkSize;
    MSG msg;

    CFile *file = new CFile;
    CString dataPath;
    CDeskcppApp *app = (CDeskcppApp *)AfxGetApp();
    dataPath = app->m_strDataPath;
    CFileException fileError;
    BOOL opened = file->Open(dataPath, CFile::modeRead | CFile::typeBinary, &fileError);
    if (!opened)
    {
        switch (fileError.m_cause)
        {
        case CFileException::fileNotFound:
        case CFileException::badPath:
        case CFileException::tooManyOpenFiles:
        case CFileException::invalidFile:
        case CFileException::badSeek:
        case CFileException::hardIO:
        case CFileException::endOfFile:
            AfxMessageBox(IDS_MSG_DATA_FILE_OPEN_ERROR);
            break;
        case CFileException::accessDenied:
        case CFileException::directoryFull:
        case CFileException::sharingViolation:
        case CFileException::lockViolation:
        case CFileException::diskFull:
            AfxMessageBox(IDS_MSG_DATA_FILE_SHARING_VIOLATION);
            break;
        default:
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            break;
        }
        AfxAbort();
        mode = GAME_MODE_FATAL_ERROR;
        return 0;
    }

    CWaitDlg *waitDlg = new CWaitDlg(AfxGetApp()->m_pMainWnd);
    CString progressText;
    progressText.LoadString(IDS_STATUS_LOADING_GAME_DATA);
    waitDlg->SetText(progressText, 1);
    AfxGetApp()->DoWaitCursor(1);
    loadCount++;
    file->Seek(0L, CFile::begin);

    done = 0;
    while (!done)
    {
        WaitMessage();
        TRY
        {
            file->Read(chunkTag, 4);
            chunkTag[4] = 0;
            file->Read(&chunkSize, sizeof(chunkSize));
        }
        CATCH(CFileException, e)
        {
            // Original header-read failure stops the loop without clearing result.
            done++;
        }
        END_CATCH

        if (!done)
        {
            PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
            if (strcmp(chunkTag, "VERS") == 0)
            {
                if (chunkSize != GAME_DATA_VERSION)
                    done++;
            }
            else if (strcmp(chunkTag, "TILE") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readTiles(file, chunkSize);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "TNAM") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readTileNames(file);
                if (!result)
                    break;
            }
#if _SPANISH
            else if (strcmp(chunkTag, "TGEN") == 0)
            {
                result = readTileGenders(file);
                if (!result)
                    break;
            }
#endif
            else if (strcmp(chunkTag, "ZONE") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readZones(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAUX") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readZoneEntitiesAndItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX2") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readZoneRewardItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX3") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readZoneTriggerItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "CHAR") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readAnimations(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "CHWP") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readAnimationState(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "CAUX") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readAnimationFlags(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "HTSP") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readHotspots(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "SNDS") == 0)
            {
                result = readSounds(file);
                if (!result)
                    break;
                UpdateAllViews(NULL, VIEW_HINT_INITIALIZE);
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
            }
            else if (strcmp(chunkTag, "PUZ2") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readPuzzles(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ACTN") == 0)
            {
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
                result = readActions(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ENDF") == 0)
                done++;
            else
            {
                long offset = chunkSize;
                file->Seek(offset, CFile::current);
                PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
            }
        }
    }

    delete file;
    if (!result)
    {
        AfxGetApp()->DoWaitCursor(-1);
        waitDlg->Close();
        delete waitDlg;
        mode = GAME_MODE_FATAL_ERROR;
        return result;
    }

    progressText.LoadString(IDS_STATUS_BUILDING_WORLD);
    waitDlg->SetText(progressText, 1);
    zoneNum = zones.GetSize();
    loadResourceSlots();
    long seed = this->randomPackedValue();
    PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
    int worldCreated = 0;
    while (!worldCreated)
    {
        int worldResult = this->generateWorld(seed);
        if (worldResult)
            worldCreated++;
        else
            seed = this->randomPackedValue();
    }
    AfxGetApp()->DoWaitCursor(-1);
    waitDlg->Close();
    PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
    delete waitDlg;
    return 1;
}

#if _SPANISH
#include "TILE.H"

// TGEN has one gender word per tile, in resource collection order.
int CDeskcppDoc::readTileGenders(CFile *file)
{
    Tile *tile;
    int count = resources.GetSize();
    int index;
    int gender;

    for (index = 0; index < count; index++) {
        tile = (Tile *)resources[index];
        file->Read(&gender, sizeof(gender));
        tile->gender = gender;
    }
    return 1;
}
#endif

#include "DESKDOC.H"
#include "PUZZLE.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

int CDeskcppDoc::readPuzzles(CFile *file)
{
    Puzzle *puzzle;
    int puzzleId;
    int done;

    done = 0;
    while (!done)
    {
        file->Read(&puzzleId, sizeof(puzzleId));
        if (puzzleId >= 0)
        {
            TRY
            {
                puzzle = new Puzzle;
            }
            CATCH_ALL(e)
            {
                THROW_LAST();
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                AfxAbort();
            }
            END_CATCH_ALL
            if (puzzle == NULL)
                return 0;
            puzzles.Add(puzzle);
            puzzle->read(file);
        }
        else
            done++;
    }
    return 1;
}

#include "ZENTITY.H"

// Auxiliary zone groups each carry an eight-byte prefix unused by these readers.
int CDeskcppDoc::readZoneEntitiesAndItems(CFile *file)
{
    Zone *zone;
    int zoneCount = zones.GetSize();
    unsigned char groupHeader[8];

    for (int zoneIndex = 0; zoneIndex < zoneCount; ++zoneIndex)
    {
        file->Read(groupHeader, sizeof groupHeader);
        zone = (Zone *)zones.GetAt(zoneIndex);
        if (zone == 0)
            return 0;
        zone->readEntitiesAndItems(file);
    }
    return 1;
}

#include "ZENTITY.H"

int CDeskcppDoc::readZoneTriggerItems(CFile *file)
{
    Zone *zone;
    int zoneCount = zones.GetSize();
    char groupHeader[8];
    int zoneIndex;

    for (zoneIndex = 0; zoneIndex < zoneCount; ++zoneIndex) {
        file->Read(groupHeader, sizeof(groupHeader));
        zone = (Zone *)zones.GetAt(zoneIndex);
        if (!zone)
            return 0;
        zone->readTriggerItems(file);
    }

    return 1;
}

#include "ZENTITY.H"

int CDeskcppDoc::readZoneRewardItems(CFile *file)
{
    Zone *zone;
    int zoneCount = zones.GetSize();
    char groupHeader[8];
    int zoneIndex;

    for (zoneIndex = 0; zoneIndex < zoneCount; ++zoneIndex) {
        file->Read(groupHeader, sizeof(groupHeader));
        zone = (Zone *)zones.GetAt(zoneIndex);
        if (!zone)
            return 0;
        zone->readRewardItems(file);
    }

    return 1;
}

#include "GAME.H"

int CDeskcppDoc::readAnimationFlags(CFile *file)
{
    ActorAnimation *loadedAnimation;
    int animationIndex;
    int done = 0;

    do {
        file->Read(&animationIndex, sizeof(animationIndex));
        if (animationIndex >= 0) {
            loadedAnimation = (ActorAnimation *)animations[animationIndex];
            if (loadedAnimation == 0)
                return 0;
            file->Read(&loadedAnimation->damage, sizeof(loadedAnimation->damage));
        } else {
            ++done;
        }
    } while (!done);

    return 1;
}

#include "GAME.H"

int CDeskcppDoc::readAnimationState(CFile *file)
{
    ActorAnimation *loadedAnimation;
    int animationIndex;
    int done = 0;

    do {
        file->Read(&animationIndex, sizeof(animationIndex));
        if (animationIndex >= 0) {
            loadedAnimation = (ActorAnimation *)animations[animationIndex];
            if (loadedAnimation == 0)
                return 0;

            file->Read(&loadedAnimation->nEffect, sizeof(loadedAnimation->nEffect));
            file->Read(&loadedAnimation->nHealth, sizeof(loadedAnimation->nHealth));
        } else {
            ++done;
        }
    } while (!done);

    return 1;
}

#include "DESKDOC.H"
#include "TILE.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

// Fixed 16-byte names rely on the file containing a NUL terminator.
int CDeskcppDoc::readTileNames(CFile *file)
{
    Tile *tile;
    int tileId;
    char tileName[TILE_NAME_SIZE];
    int done = 0;

    do {
        file->Read(&tileId, sizeof(tileId));
        if (tileId < 0) {
            ++done;
        } else {
            tile = (Tile *)resources[tileId];
            file->Read(tileName, sizeof(tileName));
            tile->name = tileName;
        }
    } while (!done);

    return 1;
}

#include "DESKDOC.H"
#include <stdlib.h>
#include <string.h>

// SNDS stores a negated count; retain only the DOS basename and extension.
int CDeskcppDoc::readSounds(CFile *file)
{
    int soundCount;
    int soundIndex;
    int pathLength;
    char storedPath[SOUND_PATH_BUFFER_SIZE];
    char soundName[SOUND_NAME_BUFFER_SIZE];
    char baseName[SOUND_BASENAME_BUFFER_SIZE];
    char extension[SOUND_EXTENSION_BUFFER_SIZE];

    file->Read(&soundCount, sizeof(soundCount));
    soundCount = -soundCount;
    for (soundIndex = 0; soundIndex < soundCount; soundIndex++) {
        file->Read(&pathLength, sizeof(pathLength));
        if (pathLength > 0) {
            file->Read(storedPath, pathLength);
            _splitpath(storedPath, NULL, NULL, baseName, extension);
            strcpy(soundName, baseName);
            strcat(soundName, extension);
            audio[soundIndex] = soundName;
        }
    }
    return 1;
}

#include "ZENTITY.H"
#include "ZACTION.H"
#include "ENTITYVW.H"
#include "DESKDOC.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

// ACTN groups contain a zone ID and action count; only -1 ends the stream.
int CDeskcppDoc::readActions(CFile *file)
{
    int done = 0;
    int zoneId;
    Zone *zone;
    int actionCount;
    int actionIndex;
    ZoneAction *action;
    MSG msg;

    do
    {
        PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
        file->Read(&zoneId, sizeof(zoneId));
        if (zoneId == -1)
            done++;
        else
        {
            zone = (Zone *)zones[zoneId];
            file->Read(&actionCount, sizeof(actionCount));
            zone->actions.SetSize(actionCount);
            for (actionIndex = 0; actionIndex < actionCount; actionIndex++)
            {
                TRY
                {
                    action = new ZoneAction;
                }
                CATCH_ALL(e)
                {
                    THROW_LAST();
                    AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                    AfxAbort();
                }
                END_CATCH_ALL
                if (action == NULL)
                    return 0;
                zone->actions[actionIndex] = action;
                action->read(file);
            }
        }
    } while (!done);
    return 1;
}

#include "ZENTITY.H"
#include "GAME.H"
#include "ENTITYVW.H"
#include "DESKDOC.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

// HTSP accepts any negative zone ID as the terminator, unlike ACTN.
int CDeskcppDoc::readHotspots(CFile *file)
{
    int done = 0;
    int zoneId;
    Zone *zone;
    int objectCount;
    int objectIndex;
    ZoneHotspot *object;
    MSG msg;

    do
    {
        PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);
        file->Read(&zoneId, sizeof(zoneId));
        if (zoneId < 0)
            done++;
        else
        {
            file->Read(&objectCount, sizeof(objectCount));
            zone = (Zone *)zones[zoneId];
            zone->objects.SetSize(objectCount);
            for (objectIndex = 0; objectIndex < objectCount; objectIndex++)
            {
                TRY
                {
                    object = new ZoneHotspot;
                }
                CATCH_ALL(e)
                {
                    THROW_LAST();
                    AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                    AfxAbort();
                }
                END_CATCH_ALL
                if (object == NULL)
                    return 0;
                object->readTypedRecord(file);
                zone->objects[objectIndex] = object;
            }
            zone->enableLoadedHotspots();
        }
    } while (!done);
    return 1;
}

#include <string.h>
#include "DESKDOC.H"
#include "RUNTIME.H"
#include "RENDER.H"
#include "RUNTIME.H"
#include "WAITDLG.H"

#pragma intrinsic(strcmp)

// MFC document loading handles the STUP startup bitmap.
// Saved worlds use the separate OnFileSave/OnLoadGame WLD stream.
void CDeskcppDoc::Serialize(CArchive& archive)
{
    if (archive.IsLoading())
    {
        CFile *file = archive.GetFile();
        int done = 0;
        char chunkTag[6];
        long chunkSize;
        while (!done)
        {
            TRY
            {
                file->Read(chunkTag, 4);
                chunkTag[4] = 0;
                file->Read(&chunkSize, sizeof(chunkSize));
            }
            CATCH(CFileException, e)
            {
                mode = GAME_MODE_FATAL_ERROR;
                done++;
            }
            END_CATCH

            if (!done)
            {
                if (strcmp(chunkTag, "VERS") == 0)
                {
                    if (chunkSize != GAME_DATA_VERSION)
                    {
                        AfxMessageBox(IDS_MSG_DATA_FILE_OPEN_ERROR);
                        done++;
                    }
                }
                else if (strcmp(chunkTag, "STUP") == 0)
                {
                    if (loadCount)
                        done++;
                    else
                    {
                        readBitmapRows(file);
                        zoneIdx = 0;
                        hideHero = 1;
                        actorGuard = 1;
                        ignoreCollisions = 0;
                        mode = GAME_MODE_SCREEN;
                        transition = SCREEN_KIND_LOADING;
                        done++;
                    }
                }
                else if (strcmp(chunkTag, "ENDF") == 0)
                    done++;
                else
                {
                    long offset = chunkSize;
                    file->Seek(offset, CFile::current);
                }
            }
        }
        UpdateAllViews(NULL);
    }
}
