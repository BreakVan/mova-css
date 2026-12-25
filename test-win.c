// Run from the repository with a disposable copy of the game resources in qa/.
#include "setup.c"
#include <stdio.h>
#include <assert.h>
int main(int argc, char **argv) {
    assert(language==LANG_BE);
    joinPath(game,L"qa",L"");
    gameFound=1;
    assert(isFile(L"qa\\cstrike\\gameinfo.txt"));
    inspectInstallation();
    printf("required=%d verified=%d conflict=%d\n",requiredFiles,verifiedFiles,hasConflict);
    for(language=0; language<3;language++){
        for(int i=0;i<=MSG_SUCCESS;i++)assert(tr(i)&&*tr(i));
        inspectInstallation();
        assert(textLength(report)>100);
    }
    language=LANG_BE;
    if(argc==2 && asciiEqual(argv[1],"undo")){
        assert(verifiedFiles==requiredFiles);
        assert(applyChanges(1));
        inspectInstallation();
        assert(!managedFiles && !hasConflict);
        puts("PASS restore");return 0;
    }
    assert(!managedFiles && !hasConflict);
    // A locked shared file must roll back earlier writes.
    HANDLE locked=CreateFileW(targetPaths[VGUI],0x80000000,1,0,3,128,0);
    assert(locked!=(HANDLE)-1);
    assert(!applyChanges(0) && !recoveryNeeded);
    CloseHandle(locked);
    inspectInstallation();
    assert(!managedFiles && !hasConflict && !exists(targetPaths[0]));
    assert(applyChanges(0));
    for (int i=HL_MENU;i<=OPTIONS;i++)
        if (i!=CHAT) assert(!payload[i] && !fileOwnership(i));
    // Fail after restoring earlier originals, then retry with a clean state.
    locked=CreateFileW(backupPaths[CHAT],0x80000000,1,0,3,128,0);
    assert(locked!=(HANDLE)-1);
    assert(!applyChanges(1) && !recoveryNeeded);
    CloseHandle(locked);
    inspectInstallation();
    assert(!hasConflict && verifiedFiles==requiredFiles);
    if(argc==2 && asciiEqual(argv[1],"legacy")) {
        // Simulate a legacy installation and a user preference change.
        prepareExtra(OPTIONS);
        assert(payload[OPTIONS]);
        int legacy=0;
        assert(installFile(OPTIONS,&legacy) && legacy);
        assert(DeleteFileW(targetPaths[OPTIONS]));
        const char changed[]="\"#Mova_ClanTag\" \"player edited\"";
        assert(writeFile(targetPaths[OPTIONS],(const BYTE*)changed,sizeof changed-1));
        int selected[FILE_COUNT]={0}; selected[OPTIONS]=1;
        assert(restoreSet(selected));
        assert(readFile(targetPaths[OPTIONS],fileBuffer)!=READ_ERROR);
        assert(asciiEqual(fileBuffer,"\"Clan Tag\" \"player edited\""));
        inspectInstallation();
    }
    assert(requiredFiles==27 && verifiedFiles==27);
    assert(!applyChanges(0));
    assert(hasKey(out[2],L"Серверы"));
    assert(hasKey(merged[0],L"Капіяваць"));
    assert(hasKey(merged[4],L"Фільтры"));
    cachedGamePath[0]=0;
    inspectInstallation();
    assert(!hasConflict && verifiedFiles==27);
    puts("PASS install, restart, server browser, VGUI, chat, rollback and 3 languages");
    return 0;
}

