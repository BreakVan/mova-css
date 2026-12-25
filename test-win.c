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
    assert(applyChanges(0));
    assert(requiredFiles==32 && verifiedFiles==32);
    assert(!applyChanges(0));
    assert(hasKey(out[2],L"Серверы"));
    assert(hasKey(merged[0],L"Капіяваць"));
    assert(hasKey(merged[4],L"Фільтры"));
    assert(hasKey(merged[2],L"Вы дадалі %name% у спіс сяброў. Карыстальнік з’явіцца ў сетцы пасля пацвярджэння запыту."));
    assert(hasKey(merged[2],L"Інверсія мышы"));
    cachedGamePath[0]=0;
    inspectInstallation();
    assert(!hasConflict && verifiedFiles==32);
    puts("PASS install, restart, server browser, VGUI, chat, options and 3 languages");
    return 0;
}
