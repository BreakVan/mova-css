#pragma once
// Уласныя кнопкі не залежаць ад мовы Windows.
static const wchar_t *noticeBody;
static int ask;
static INT_PTR noticeProc(HANDLE h,DWORD m,INT_PTR wp,INT_PTR lp) {
    if(m==WM_INITDIALOG){
        int height=textLength(noticeBody)>440 ? 560 : 260;
        int screen=GetSystemMetrics(1);
        if(height>screen-60)height=screen-60;
        SetWindowTextW(h,APP);
        SetWindowPos(h,0,(GetSystemMetrics(0)-660)/2,(screen-height)/2,660,height,4);
        HANDLE field=CreateWindowExW(0,L"EDIT",noticeBody,0x50310844,16,14,610,height-125,h,(HANDLE)9,0,0);
        HANDLE close=CreateWindowExW(0,L"BUTTON",tr(ask?MSG_CANCEL:MSG_CLOSE),0x50010001,
            465,height-94,156,36,h,(HANDLE)2,0,0);
        HANDLE yes=ask?CreateWindowExW(0,L"BUTTON",tr(MSG_YES),0x50010000,
            286,height-94,164,36,h,(HANDLE)6,0,0):0;
        static HANDLE font;
        if(!font)font=CreateFontW(-16,0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
        SendMessageW(field,48,(INT_PTR)font,1);
        SendMessageW(close,48,(INT_PTR)font,1);
        if(yes)SendMessageW(yes,48,(INT_PTR)font,1);
        return 1;
    }
    if(m==WM_CLOSE || (m==WM_COMMAND && ((wp&65535)==2 || (wp&65535)==6))){
        EndDialog(h,m==WM_CLOSE?2:wp&65535);
        return 1;
    }
    return 0;
}
static int notice(HANDLE parent,const wchar_t *body,int confirm) {
    static DWORD dlg[8]={0x80c80880};
    ask=confirm;
    noticeBody=body;
    return (int)DialogBoxIndirectParamW(GetModuleHandleW(0),dlg,parent,noticeProc,0);
}
