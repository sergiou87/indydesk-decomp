// Paired Win16 WLD save/load commands.
// Included by DESKDOC.CPP in translation-unit order.

// GAME.H disables MFC inlines; the save and load handlers inline the
// collection accessors and CFileDialog::GetPathName.
#include "RESOURCE.H"
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif
#ifndef _AFXDLGS_INLINE
#define _AFXDLGS_INLINE inline
#include <afxdlgs.inl>
#endif

// WLD format: nine-byte magic, seed, selections, 100 nine-word cells,
// linked-zone blocks ending in (-1,-1), inventory IDs, then actor/timing state.
// Keep this explicit field order paired with OnLoadGame; do not dump MapCell storage.
void CDeskcppDoc::OnFileSave()
{
    CString fileName;
    CString filter;
    int count, index, mapColumn, inventoryCount, sampleCount, endMarker, zoneIndex, sampleTotal;
    long savedElapsed;
    filter.LoadString(IDS_SAVE_WORLD_FILTER);

    if (mode == GAME_MODE_SCRIPT || mode == GAME_MODE_SCREEN ||
        mode == GAME_MODE_ZONE_TRANSITION || mode == GAME_MODE_WORLD_START ||
        result != 0)
        return;
    if (status > 99 && band >= 3)
        return;

    POSITION pos = GetFirstViewPosition();
    CView *pView = NULL;
    if (pos != NULL)
        pView = GetNextView(pos);
    int savedMode = mode;
    mode = GAME_MODE_SUSPENDED;

    CFileDialog *fileDlg = new CFileDialog(FALSE, "WLD", "SAVEGAME.WLD",
        OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, NULL);
    // Original allocation failure leaves the document paused in mode zero.
    if (fileDlg == NULL)
        return;
    fileDlg->m_ofn.Flags &= ~OFN_SHOWHELP;

    if (fileDlg->DoModal() == IDOK) {
        {
            CString path = fileDlg->m_ofn.lpstrFile;
            char *pathBuffer = path.GetBuffer(200);
            fileName = pathBuffer;
        }
        CFile *file = new CFile;
        CFileException fileError;
        if (!file->Open(fileName, CFile::modeCreate | CFile::modeReadWrite, &fileError)) {
            switch (fileError.m_cause) {
            case CFileException::generic:
            case CFileException::fileNotFound:
            case CFileException::badPath:
            case CFileException::tooManyOpenFiles:
            case CFileException::invalidFile:
            case CFileException::removeCurrentDir:
            case CFileException::badSeek:
            case CFileException::hardIO:
            case CFileException::sharingViolation:
            case CFileException::lockViolation:
            case CFileException::endOfFile:
                AfxMessageBox(IDS_MSG_FILE_CREATE_ERROR);
                delete fileDlg;
                break;
            case CFileException::accessDenied:
            case CFileException::directoryFull:
            case CFileException::diskFull:
                AfxMessageBox(IDS_MSG_DISK_FULL_OR_WRITE_PROTECTED);
                delete fileDlg;
                break;
            default:
                AfxMessageBox(IDS_MSG_FILE_CREATE_ERROR);
                delete fileDlg;
                break;
            }
            mode = savedMode;
            ((CDeskcppView *)pView)->m_bBusy = 0;
            return;
        }

        file->Write("INDYSAV44", sizeof("INDYSAV44") - 1);
        file->Write(&seed, sizeof(seed));
        count = questIds.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; index++) {
            int value = questIds[index];
            file->Write(&value, sizeof(value));
        }
        for (index = 0; index < WORLD_GRID_SIZE; index++) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; mapColumn++) {
                MapCell *cell = &worldCells[index][mapColumn];
                file->Write(&cell->visited, sizeof(cell->visited));
                file->Write(&cell->objectiveComplete, sizeof(cell->objectiveComplete));
                file->Write(&cell->rewardComplete, sizeof(cell->rewardComplete));
                file->Write(&cell->zoneId, sizeof(cell->zoneId));
                file->Write(&cell->questStep, sizeof(cell->questStep));
                file->Write(&cell->requiredTileId, sizeof(cell->requiredTileId));
                file->Write(&cell->rewardTileId, sizeof(cell->rewardTileId));
                file->Write(&cell->interactionTileId, sizeof(cell->interactionTileId));
                file->Write(&cell->type, sizeof(cell->type));
            }
        }
        for (index = 0; index < WORLD_GRID_SIZE; index++) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; mapColumn++) {
                MapCell *cell = &worldCells[index][mapColumn];
                if (cell->zoneId >= 0) {
                    file->Write(&index, sizeof(index));
                    file->Write(&mapColumn, sizeof(mapColumn));
                    this->writeLinkedZones(file,
                        cell->zoneId, cell->visited);
                }
            }
        }
        endMarker = -1;
        file->Write(&endMarker, sizeof(endMarker));
        file->Write(&endMarker, sizeof(endMarker));
        inventoryCount = inventory.GetSize();
        file->Write(&inventoryCount, sizeof(inventoryCount));
        for (index = 0; index < inventoryCount; index++) {
            InventoryEntry *item = (InventoryEntry *)inventory[index];
            int id = findTile(item->tile);
            file->Write(&id, sizeof(id));
        }
        zoneIndex = this->findZone(activeZone);
        file->Write(&zoneIndex, sizeof(zoneIndex));
        file->Write(&column, sizeof(column));
        file->Write(&row, sizeof(row));
        if (animation == NULL) {
            int none = -1;
            file->Write(&none, sizeof(none));
        } else {
            count = animations.GetSize();
            for (index = 0; index < count; index++) {
                if (animations[index] == animation) {
                    int animationIndex = index;
                    file->Write(&animationIndex, sizeof(animationIndex));
                    break;
                }
            }
        }
        file->Write(&actorX, sizeof(actorX));
        file->Write(&actorY, sizeof(actorY));
        file->Write(&status, sizeof(status));
        file->Write(&band, sizeof(band));
        file->Write(&difficulty, sizeof(difficulty));
        // Original saves baseline - now; the loader subtracts that signed value.
        savedElapsed = (long)difftime(startSec, time(NULL));
        file->Write(&savedElapsed, sizeof(savedElapsed));
        file->Write(&scale, sizeof(scale));
        sampleCount = diffHist.GetSize();
        file->Write(&sampleCount, sizeof(sampleCount));
        sampleTotal = 0;
        for (int k = 0; k < sampleCount; k++)
            sampleTotal += diffHist[k];
        file->Write(&sampleTotal, sizeof(sampleTotal));
        file->Close();
        delete file;
        delete fileDlg;
        mode = savedMode;
    } else {
        delete fileDlg;
        mode = savedMode;
        ((CDeskcppView *)pView)->m_bBusy = 0;
    }
}

// Read the explicit Win16 WLD fields, rebuild inventory, then enter transition mode.

void CDeskcppDoc::OnLoadGame()
{
    CString fileName;
    int savedMode;
    UINT result;

    if (this->result == 0)
        result = AfxMessageBox(IDS_MSG_CONFIRM_LOAD_WORLD, MB_YESNO, 0);
    else
        result = IDYES;
    if (result != IDYES)
        return;

    CString filter;
    filter.LoadString(IDS_LOAD_WORLD_FILTER);
    CFileDialog *fileDlg = new CFileDialog(TRUE, "WLD", "*.WLD",
        OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_FILEMUSTEXIST, filter, NULL);
    if (fileDlg == NULL)
        return;
    fileDlg->m_ofn.Flags &= ~OFN_SHOWHELP;

    // Retain the original defensive branch despite result's unsigned type.
    if (result < 0) {
        TRACE0("OnLoadGame: invalid confirmation result\n");
        delete fileDlg;
    } else if (fileDlg->DoModal() == IDOK) {
        {
            CString path = fileDlg->GetPathName();
            char *pathBuffer = path.GetBuffer(200);
            fileName = pathBuffer;
        }
        POSITION pos = GetFirstViewPosition();
        CDeskcppView *view = NULL;
        if (pos != NULL)
            view = (CDeskcppView *)GetNextView(pos);
        savedMode = this->mode;
        if (savedMode == GAME_MODE_SCRIPT)
            return;
        this->mode = GAME_MODE_SUSPENDED;
        view->m_bBusy = 1;

        CFile *file = new CFile;
        CFileException fileError;
        result = file->Open(fileName, CFile::modeRead, &fileError);
        if (!result) {
            switch (fileError.m_cause) {
            case CFileException::generic:
            case CFileException::fileNotFound:
            case CFileException::badPath:
            case CFileException::tooManyOpenFiles:
            case CFileException::removeCurrentDir:
            case CFileException::badSeek:
            case CFileException::hardIO:
            case CFileException::sharingViolation:
            case CFileException::lockViolation:
            case CFileException::endOfFile:
                AfxMessageBox(IDS_MSG_FILE_OPEN_ERROR);
                delete fileDlg;
                this->mode = savedMode;
                view->m_bBusy = 0;
                break;
            case CFileException::accessDenied:
            case CFileException::invalidFile:
            case CFileException::directoryFull:
            case CFileException::diskFull:
                AfxMessageBox(IDS_MSG_FILE_OPEN_ERROR);
                delete fileDlg;
                this->mode = savedMode;
                view->m_bBusy = 0;
                break;
            default:
                AfxMessageBox(IDS_MSG_FILE_OPEN_ERROR);
                delete fileDlg;
                this->mode = savedMode;
                view->m_bBusy = 0;
                break;
            }
            return;
        }

        char header[SAVE_HEADER_BUFFER_SIZE];
        file->Read(header, sizeof(header) - 1);
        header[sizeof(header) - 1] = 0;
        if (strcmp(header, "INDYSAV44") != 0) {
            delete fileDlg;
            AfxMessageBox(IDS_MSG_INVALID_SAVED_WORLD);
            this->mode = savedMode;
            view->m_bBusy = 0;
            return;
        }

        this->resetWorld(0L, 1);
        this->result = 0;
        this->endState = 0;
        file->Read(&this->seed, sizeof(this->seed));
        int selectionCount;
        file->Read(&selectionCount, sizeof(selectionCount));
        this->questIds.RemoveAll();
        this->questIds.SetSize(selectionCount);
        int i;
        for (i = 0; i < selectionCount; i++) {
            int value;
            file->Read(&value, sizeof(value));
            this->questIds[i] = value;
            if (selectionCount - i - 1 == 0) {
                this->recordIndex = value;
                Puzzle *record = (Puzzle *)this->puzzles.GetAt(value);
                this->goalTile = record->id;
            }
        }

        MapCell *cell;
        int mapColumn;
        for (i = 0; i < WORLD_GRID_SIZE; i++) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; mapColumn++) {
                cell = &worldCells[i][mapColumn];
                file->Read(&cell->visited, sizeof(cell->visited));
                file->Read(&cell->objectiveComplete, sizeof(cell->objectiveComplete));
                file->Read(&cell->rewardComplete, sizeof(cell->rewardComplete));
                file->Read(&cell->zoneId, sizeof(cell->zoneId));
                file->Read(&cell->questStep, sizeof(cell->questStep));
                file->Read(&cell->requiredTileId, sizeof(cell->requiredTileId));
                file->Read(&cell->rewardTileId, sizeof(cell->rewardTileId));
                file->Read(&cell->interactionTileId, sizeof(cell->interactionTileId));
                file->Read(&cell->type, sizeof(cell->type));
                if (cell->zoneId >= 0)
                    this->worldZones[i][mapColumn] = (Zone *)this->zones[cell->zoneId];
            }
        }

        int done = 0;
        do {
            int savedRow, savedColumn;
            file->Read(&savedRow, sizeof(savedRow));
            file->Read(&savedColumn, sizeof(savedColumn));
            if (savedColumn == -1 && savedRow == -1)
                done++;
            else {
                int zoneIndex, includeTiles;
                file->Read(&zoneIndex, sizeof(zoneIndex));
                file->Read(&includeTiles, sizeof(includeTiles));
                this->readLinkedZones(file, zoneIndex, includeTiles);
            }
        } while (!done);

        CObject *entry;
        int inventoryCount = this->inventory.GetSize();
        for (i = 0; i < inventoryCount; i++) {
            // This is a slot-address check, not a test of the stored object pointer.
            if (this->mode == GAME_MODE_SUSPENDED && &this->inventory[i] != NULL) {
                entry = this->inventory[i];
            } else {
                TRACE0("OnLoadGame: unexpected inventory cleanup state\n");
                entry = this->inventory[i];
            }
            delete entry;
        }
        this->inventory.RemoveAll();
        file->Read(&inventoryCount, sizeof(inventoryCount));
        for (i = 0; i < inventoryCount; i++) {
            int tileId;
            file->Read(&tileId, sizeof(tileId));
            Tile *tile = (Tile *)this->resources[tileId];
            InventoryEntry *item;
            TRY
            {
                item = new InventoryEntry;
            }
            CATCH_ALL(ex)
            {
                THROW_LAST();
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                AfxAbort();
            }
            END_CATCH_ALL
            item->tile = tile;
            item->name = tile->name;
            this->inventory.Add(item);
        }

        int zoneTarget;
        file->Read(&zoneTarget, sizeof(zoneTarget));
        view->nZone = zoneTarget;
        view->nStep = 0;
        file->Read(&this->column, sizeof(this->column));
        file->Read(&this->row, sizeof(this->row));
        int animationIndex;
        file->Read(&animationIndex, sizeof(animationIndex));
        if (animationIndex < 0)
            this->animation = NULL;
        else
            this->animation = (ActorAnimation *)this->animations[animationIndex];
        file->Read(&this->actorX, sizeof(this->actorX));
        file->Read(&this->actorY, sizeof(this->actorY));
        file->Read(&this->status, sizeof(this->status));
        file->Read(&this->band, sizeof(this->band));
        file->Read(&this->difficulty, sizeof(this->difficulty));
        long savedElapsed;
        file->Read(&savedElapsed, sizeof(savedElapsed));
        long currentTime = time(NULL);
        this->startSec = currentTime - savedElapsed;
        file->Read(&this->scale, sizeof(this->scale));
        this->diffHist.RemoveAll();
        int sampleCount, sampleTotal;
        file->Read(&sampleCount, sizeof(sampleCount));
        file->Read(&sampleTotal, sizeof(sampleTotal));
        if (sampleCount > 0 && sampleTotal > 0) {
            int sampleShare = sampleTotal / sampleCount;
            this->diffHist.SetSize(sampleCount);
            for (int k = 0; k < sampleCount; k++)
                this->diffHist[k] = sampleShare;
        }
        file->Close();
        delete file;
        delete fileDlg;

        for (i = 0; i < WORLD_GRID_SIZE; i++) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; mapColumn++) {
                if (this->worldCells[i][mapColumn].zoneId >= 0 && this->worldCells[i][mapColumn].visited == 0)
                    this->refreshObjectTiles(this->worldCells[i][mapColumn].zoneId);
            }
        }
        this->goalLog.Add(this->recordIndex);
        view->m_bBusy = 0;
        this->endState = 0;
        this->busy = 1;
        this->actorGuard = 1;
        this->transition = 0;
        this->mode = GAME_MODE_WORLD_START;
        return;
    } else {
        delete fileDlg;
        if (result != IDYES)
            TRACE0("OnLoadGame: unexpected confirmation result\n");
    }
}
