#include "GUI.h"
#include "Algorithms.h"
#include <string>
#include <sstream>
#include <cstdlib>
#include <commdlg.h>
#include <shellapi.h>

#define ID_BTN_LOGIN 201
#define ID_BTN_LOGOUT 202
#define ID_BTN_ADD 203
#define ID_BTN_SORT 204
#define ID_BTN_DELETE 205
#define ID_LISTBOX 206
#define ID_COMBO_TYPE 207
#define ID_BTN_GOTO_REG 208
#define ID_BTN_REGISTER 209
#define ID_BTN_BACK_LOGIN 210
#define ID_COMBO_ROLE 211
#define ID_BTN_BUY 212
#define ID_BTN_APPROVE 213
#define ID_BTN_PROCESS 214
#define ID_BTN_UPLOAD 215
#define ID_VERIFY_LIST 216
#define ID_BTN_OPEN_DOC 217
#define ID_BTN_APPROVE_ACC 218
#define ID_BTN_REJECT_ACC 219
#define ID_BTN_CAR_IMG1 220
#define ID_BTN_CAR_IMG2 221
#define ID_BTN_OWNER_DOC 222
#define ID_BTN_BODY_DOC 223
#define ID_BTN_DETAILS 224
#define ID_BTN_PAY_CHAPA 225

GUI* g_GUI = NULL;
static string g_pendingDocPath = ""; 
static string g_pendingImg1 = "";
static string g_pendingImg2 = "";
static string g_pendingOwnerDoc = "";
static string g_pendingBodyDoc = "";

GUI::GUI(HINSTANCE hInst, StorageManager* st)
    : hInstance(hInst), storage(st), currentUser(NULL),
      currentState(STATE_LOGIN), hoveredSideBtn(-1), totalCommission(0.0), selectedListing(NULL) {
    g_GUI = this;
    GdiplusStartupInput gdiplusStartupInput;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
    if(storage){ storage->loadListings(listings); storage->loadAccounts(accounts); storage->loadOrders(orderQueue); }
    for(int i=0;i<listings.getSize();i++){ Listing* it=*listings.get(i); hashTable.insert(it->id,it); bst.insert(it); }

    hFontTitle  = CreateFont(30,0,0,0,FW_BOLD,  FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH|FF_SWISS,"Segoe UI");
    hFontBold   = CreateFont(18,0,0,0,FW_BOLD,  FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH|FF_SWISS,"Segoe UI");
    hFontNormal = CreateFont(16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH|FF_SWISS,"Segoe UI");
    hFontSmall  = CreateFont(13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH|FF_SWISS,"Segoe UI");

    hBgBrush      = CreateSolidBrush(BG_CLR);
    hSidebarBrush = CreateSolidBrush(SIDEBAR_CLR);
    hHeaderBrush  = CreateSolidBrush(HEADER_CLR);
    hLogoImage    = (HBITMAP)LoadImage(NULL,"logo.bmp",IMAGE_BITMAP,0,0,LR_LOADFROMFILE);
}

GUI::~GUI(){
    GdiplusShutdown(gdiplusToken);
    if(storage){ storage->saveListings(listings); storage->saveAccounts(accounts); storage->saveOrders(orderQueue); }
    for(int i=0;i<listings.getSize();i++) delete *listings.get(i);
    for(int i=0;i<accounts.getSize();i++) delete *accounts.get(i);
    while(!orderQueue.isEmpty()) delete orderQueue.dequeue();
    DeleteObject(hFontTitle); DeleteObject(hFontBold); DeleteObject(hFontNormal); DeleteObject(hFontSmall);
    DeleteObject(hBgBrush); DeleteObject(hSidebarBrush); DeleteObject(hHeaderBrush);
    if(hLogoImage) DeleteObject(hLogoImage);
}

int GUI::run(){
    WNDCLASS wc={0};
    wc.lpfnWndProc=WindowProc; wc.hInstance=hInstance; wc.lpszClassName="BrokerApp";
    wc.hbrBackground=hBgBrush; wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    RegisterClass(&wc);
    hwndMain=CreateWindowEx(0,"BrokerApp","Online Broker Management System",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1050,680,NULL,NULL,hInstance,NULL);
    if(!hwndMain) return 0;
    ShowWindow(hwndMain,SW_SHOW); UpdateWindow(hwndMain);
    MSG msg={0};
    while(GetMessage(&msg,NULL,0,0)){ TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}

void GUI::paintBackground(HWND hwnd, HDC hdc){
    RECT rc; GetClientRect(hwnd,&rc);
    RECT sidebar={0,0,SIDEBAR_W,rc.bottom}; FillRect(hdc,&sidebar,hSidebarBrush);
    RECT header={SIDEBAR_W,0,rc.right,60};  FillRect(hdc,&header,hHeaderBrush);
    RECT content={SIDEBAR_W,60,rc.right,rc.bottom}; FillRect(hdc,&content,hBgBrush);

    // Draw PORTAL logo directly on sidebar
    SetBkMode(hdc,TRANSPARENT); SetTextColor(hdc,RGB(248, 250, 252));
    SelectObject(hdc,hFontBold); RECT pr={15,15,SIDEBAR_W,60};
    DrawText(hdc,"PORTAL",-1,&pr,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
}

void GUI::drawSidebarButton(LPDRAWITEMSTRUCT dis, const char* label){
    HDC dc=dis->hDC; RECT r=dis->rcItem;
    bool hot=(dis->itemState&ODS_SELECTED);
    HBRUSH br=CreateSolidBrush(hot?RGB(61, 184, 58):SIDEBAR_CLR);
    FillRect(dc,&r,br); DeleteObject(br);
    if(hot){
        RECT strip={r.left,r.top,r.left+4,r.bottom};
        HBRUSH ab=CreateSolidBrush(RGB(255, 255, 255)); FillRect(dc,&strip,ab); DeleteObject(ab);
    }
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(241, 245, 249));
    SelectObject(dc,g_GUI->hFontNormal);
    RECT tr={r.left+20,r.top,r.right,r.bottom};
    DrawText(dc,label,-1,&tr,DT_SINGLELINE|DT_VCENTER|DT_LEFT);
}

void GUI::drawCustomButton(LPDRAWITEMSTRUCT dis, const char* label, COLORREF color){
    HDC dc=dis->hDC; RECT r=dis->rcItem;
    bool hot=(dis->itemState&ODS_SELECTED);
    // Draw rounded-like box (simple rect for now but with better color)
    HBRUSH br=CreateSolidBrush(hot?RGB(226, 232, 240):RGB(255, 255, 255));
    HPEN pen=CreatePen(PS_SOLID, 1, hot?color:RGB(203, 213, 225));
    HBRUSH oldB=(HBRUSH)SelectObject(dc,br);
    HPEN oldP=(HPEN)SelectObject(dc,pen);
    Rectangle(dc, r.left, r.top, r.right, r.bottom);
    SelectObject(dc,oldB); SelectObject(dc,oldP);
    DeleteObject(br); DeleteObject(pen);

    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc, hot?color:RGB(71, 85, 105));
    SelectObject(dc,g_GUI->hFontNormal);
    DrawText(dc,label,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_CENTER);
}

void GUI::hideAll(){
    HWND all[]={
        hLogoControl,hLoginTitle,hLoginSubtitle,hUserLabel,hPassLabel,hUserEdit,hPassEdit,hBtnLogin,hBtnGoToRegister,
        hRegTitle,hRegSubtitle,hRegUserLabel,hRegPassLabel,hRegRoleLabel,hRegUserEdit,hRegPassEdit,hRegRoleCombo,hBtnRegister,hBtnBackToLogin,
        hDashTitle,hUserWelcome,hwndList,hTypeCombo,hPrice,hLocation,hParam1,hParam2,
        hLblType,hLblPrice,hLblLoc,hLblP1,hLblP2,hBtnAdd,
        hBtnLogout,hBtnSort,hBtnDelete,hBtnBuy,hBtnApprove,hBtnProcess,
        hReportTitle,hReportBox,
        hBtnUploadDoc,hDocStatusLabel,
        hVerifyTitle,hVerifyList,hBtnOpenDoc,hBtnApproveAcc,hBtnRejectAcc,
        hLblImg1,hBtnCarImg1,hLblImg2,hBtnCarImg2,hLblOwner,hBtnOwnerDoc,hLblBody,hBtnBodyDoc,
        hBtnDetails,hBtnPayChapa,
        hDetailPanel, hMainImgCtrl, hTitleLbl, hPriceLbl, hStatusLbl, hContactBtn, hBtnPayChapa, hBtnApproveItem
    };
    for(int i=0;i<(int)(sizeof(all)/sizeof(HWND));i++) if(all[i]) ShowWindow(all[i],SW_HIDE);
}

void GUI::showLogin(){
    hideAll();
    SetWindowPos(hLogoControl, NULL, 0, 0, LOGIN_HALF_W, 680, SWP_NOZORDER);
    ShowWindow(hLogoControl,SW_SHOW);
    ShowWindow(hLoginTitle,SW_SHOW); ShowWindow(hLoginSubtitle,SW_SHOW);
    ShowWindow(hUserLabel,SW_SHOW); ShowWindow(hUserEdit,SW_SHOW);
    ShowWindow(hPassLabel,SW_SHOW); ShowWindow(hPassEdit,SW_SHOW);
    ShowWindow(hBtnLogin,SW_SHOW); ShowWindow(hBtnGoToRegister,SW_SHOW);
    SetWindowText(hUserEdit,""); SetWindowText(hPassEdit,"");
}

void GUI::showRegister(){
    hideAll();
    g_pendingDocPath = ""; 
    SetWindowPos(hLogoControl, NULL, 0, 0, LOGIN_HALF_W, 680, SWP_NOZORDER);
    ShowWindow(hLogoControl,SW_SHOW);
    ShowWindow(hRegTitle,SW_SHOW); ShowWindow(hRegSubtitle,SW_SHOW);
    ShowWindow(hRegUserLabel,SW_SHOW); ShowWindow(hRegUserEdit,SW_SHOW);
    ShowWindow(hRegPassLabel,SW_SHOW); ShowWindow(hRegPassEdit,SW_SHOW);
    ShowWindow(hRegRoleLabel,SW_SHOW); ShowWindow(hRegRoleCombo,SW_SHOW);
    ShowWindow(hDocStatusLabel,SW_SHOW); ShowWindow(hBtnUploadDoc,SW_SHOW);
    ShowWindow(hBtnRegister,SW_SHOW); ShowWindow(hBtnBackToLogin,SW_SHOW);
    SetWindowText(hDocStatusLabel,"Attach your ID document");
    SetWindowText(hRegUserEdit,""); SetWindowText(hRegPassEdit,"");
    SendMessage(hRegRoleCombo,CB_SETCURSEL,0,0);
}
void GUI::showDashboard(){
    hideAll();
    SetWindowPos(hLogoControl, NULL, 0, 0, SIDEBAR_W, 680, SWP_NOZORDER);
    string roleStr=(currentUser->role==ROLE_ADMIN)?"Admin":(currentUser->role==ROLE_SELLER)?"Seller":"Buyer";

    // Update welcome text with role and verification status
    string statStr = (currentUser->status==ACC_VERIFIED) ? " [VERIFIED]" : (currentUser->status==ACC_REJECTED) ? " [REJECTED]" : " [PENDING]";
    if(currentUser->role==ROLE_ADMIN) statStr = ""; // admin doesn't need status badge
    
    string welcome="  "+currentUser->username+"   ["+roleStr+"]" + statStr;
    SetWindowText(hUserWelcome,welcome.c_str());
    
    ShowWindow(hDashTitle,SW_SHOW); ShowWindow(hUserWelcome,SW_SHOW);
    ShowWindow(hwndList,SW_SHOW);
    ShowWindow(hBtnLogout,SW_SHOW); ShowWindow(hBtnSort,SW_SHOW);
    ShowWindow(hReportTitle,SW_SHOW); ShowWindow(hReportBox,SW_SHOW);

    if(currentUser->role==ROLE_ADMIN||currentUser->role==ROLE_SELLER){
        ShowWindow(hLblType,SW_SHOW); ShowWindow(hTypeCombo,SW_SHOW);
        ShowWindow(hLblPrice,SW_SHOW); ShowWindow(hPrice,SW_SHOW);
        ShowWindow(hLblLoc,SW_SHOW); ShowWindow(hLocation,SW_SHOW);
        ShowWindow(hLblP1,SW_SHOW); ShowWindow(hParam1,SW_SHOW);
        ShowWindow(hLblP2,SW_SHOW); ShowWindow(hParam2,SW_SHOW);
        ShowWindow(hBtnAdd,SW_SHOW);
        
        int type = SendMessage(hTypeCombo, CB_GETCURSEL, 0, 0);
        int RX = SIDEBAR_W + 520;
        
        if(type == 1){ // CAR
            ShowWindow(hLblImg1, SW_SHOW); ShowWindow(hBtnCarImg1, SW_SHOW);
            ShowWindow(hLblImg2, SW_SHOW); ShowWindow(hBtnCarImg2, SW_SHOW);
            ShowWindow(hLblOwner, SW_SHOW); ShowWindow(hBtnOwnerDoc, SW_SHOW);
            ShowWindow(hLblBody, SW_SHOW); ShowWindow(hBtnBodyDoc, SW_SHOW);
            
            // Move Add button and Stats down
            SetWindowPos(hBtnAdd, NULL, RX, 495, 240, 38, SWP_NOZORDER);
            SetWindowPos(hReportTitle, NULL, RX, 545, 240, 22, SWP_NOZORDER);
            SetWindowPos(hReportBox, NULL, RX, 570, 240, 60, SWP_NOZORDER); // Shorter box
        } else { // HOUSE
            ShowWindow(hLblImg1, SW_HIDE); ShowWindow(hBtnCarImg1, SW_HIDE);
            ShowWindow(hLblImg2, SW_HIDE); ShowWindow(hBtnCarImg2, SW_HIDE);
            ShowWindow(hLblOwner, SW_HIDE); ShowWindow(hBtnOwnerDoc, SW_HIDE);
            ShowWindow(hLblBody, SW_HIDE); ShowWindow(hBtnBodyDoc, SW_HIDE);
            
            // Move Add button and Stats up
            SetWindowPos(hBtnAdd, NULL, RX, 385, 240, 38, SWP_NOZORDER);
            SetWindowPos(hReportTitle, NULL, RX, 440, 240, 22, SWP_NOZORDER);
            SetWindowPos(hReportBox, NULL, RX, 465, 240, 130, SWP_NOZORDER);
        }
        ShowWindow(hReportTitle, SW_SHOW); ShowWindow(hReportBox, SW_SHOW);
    }
    if(currentUser->role==ROLE_ADMIN){
        ShowWindow(hBtnDelete,SW_SHOW); ShowWindow(hBtnApprove,SW_SHOW); ShowWindow(hBtnProcess,SW_SHOW);
        ShowWindow(hVerifyTitle,SW_SHOW); ShowWindow(hVerifyList,SW_SHOW);
        ShowWindow(hBtnOpenDoc,SW_SHOW); ShowWindow(hBtnApproveAcc,SW_SHOW); ShowWindow(hBtnRejectAcc,SW_SHOW);
    }
    if(currentUser->role==ROLE_BUYER) {
        ShowWindow(hBtnBuy,SW_SHOW);
        // Detail panel controls are shown only when an item is selected
        selectedListing = NULL;
    }

    // Explicitly hide the registration-screen upload controls on dashboard
    ShowWindow(hBtnUploadDoc, SW_HIDE); ShowWindow(hDocStatusLabel, SW_HIDE);

    populateList();
    populateVerifyList();
}

void GUI::attemptLogin(){
    char u[100],p[100];
    GetWindowText(hUserEdit,u,100); GetWindowText(hPassEdit,p,100);
    string us(u),ps(p);
    for(int i=0;i<accounts.getSize();i++){
        Account* a=*accounts.get(i);
        if(a->username==us&&a->password==ps){ currentUser=a; currentState=STATE_DASHBOARD; showDashboard(); return; }
    }
    MessageBox(hwndMain,"Invalid username or password!","Login Failed",MB_OK|MB_ICONERROR);
}

void GUI::attemptRegister(){
    char u[100],p[100];
    GetWindowText(hRegUserEdit,u,100); GetWindowText(hRegPassEdit,p,100);
    string us(u),ps(p);
    if(us==""||ps==""){ MessageBox(hwndMain,"Fields cannot be empty!","Error",MB_OK|MB_ICONERROR); return; }
    if(g_pendingDocPath.empty()){ MessageBox(hwndMain,"Please attach your ID document before registering!","No Document",MB_OK|MB_ICONWARNING); return; }
    for(int i=0;i<accounts.getSize();i++){ Account* a=*accounts.get(i); if(a->username==us){ MessageBox(hwndMain,"Username taken!","Error",MB_OK|MB_ICONERROR); return; } }
    int ri=SendMessage(hRegRoleCombo,CB_GETCURSEL,0,0);
    UserRole role=(ri==1)?ROLE_SELLER:ROLE_BUYER;
    Account* newAcc=new Account(us,ps,role);
    newAcc->documentPath=g_pendingDocPath;
    g_pendingDocPath=""; // clear for next time
    accounts.add(newAcc);
    storage->saveAccounts(accounts);
    MessageBox(hwndMain,"Account created with your ID document!\nAdmin will verify your account before you can trade.","Success",MB_OK|MB_ICONINFORMATION);
    showLogin();
}

void GUI::logout(){ currentUser=NULL; currentState=STATE_LOGIN; showLogin(); InvalidateRect(hwndMain,NULL,TRUE); }

void GUI::uploadDocument(){
    char fn[MAX_PATH]="";
    OPENFILENAME ofn={0};
    ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=hwndMain; ofn.lpstrFile=fn; ofn.nMaxFile=MAX_PATH;
    ofn.lpstrFilter="Documents\0*.pdf;*.png;*.jpg;*.jpeg;*.bmp\0All Files\0*.*\0";
    ofn.lpstrTitle="Select Your ID Document"; ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
    if(GetOpenFileName(&ofn)){
        if(currentState==STATE_REGISTER){
            // During registration: just store path temporarily and update label
            g_pendingDocPath=string(fn);
            string short_name=g_pendingDocPath.size()>40?"..."+g_pendingDocPath.substr(g_pendingDocPath.size()-37):g_pendingDocPath;
            SetWindowText(hDocStatusLabel,("Selected: "+short_name).c_str());
        } else if(currentUser){
            // From dashboard: update existing account
            currentUser->documentPath=string(fn);
            storage->saveAccounts(accounts);
            MessageBox(hwndMain,"ID Document updated. Awaiting admin approval.","Uploaded",MB_OK|MB_ICONINFORMATION);
            showDashboard();
        }
    }
}

void GUI::uploadCarFile(int id){
    char fn[MAX_PATH]="";
    OPENFILENAME ofn={0};
    ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=hwndMain; ofn.lpstrFile=fn; ofn.nMaxFile=MAX_PATH;
    ofn.lpstrFilter="Images/Docs\0*.png;*.jpg;*.jpeg;*.pdf;*.bmp\0All Files\0*.*\0";
    ofn.lpstrTitle="Select File"; ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
    if(GetOpenFileName(&ofn)){
        string path = string(fn);
        string short_name = path.size()>20 ? "..."+path.substr(path.size()-17) : path;
        if(id==ID_BTN_CAR_IMG1){ g_pendingImg1=path; SetWindowText(hLblImg1, short_name.c_str()); }
        else if(id==ID_BTN_CAR_IMG2){ g_pendingImg2=path; SetWindowText(hLblImg2, short_name.c_str()); }
        else if(id==ID_BTN_OWNER_DOC){ g_pendingOwnerDoc=path; SetWindowText(hLblOwner, short_name.c_str()); }
        else if(id==ID_BTN_BODY_DOC){ g_pendingBodyDoc=path; SetWindowText(hLblBody, short_name.c_str()); }
    }
}

void GUI::populateVerifyList(){
    if(!hVerifyList) return;
    SendMessage(hVerifyList,LB_RESETCONTENT,0,0);
    for(int i=0;i<accounts.getSize();i++){
        Account* a=*accounts.get(i);
        if(a->role==ROLE_ADMIN) continue;
        string stat=(a->status==ACC_VERIFIED)?"[OK] ":(a->status==ACC_REJECTED)?"[X] ":"[?] ";
        string roleStr=(a->role==ROLE_SELLER)?"Seller":"Buyer";
        string hasDoc=a->documentPath.empty()?" (No doc)":" (Doc uploaded)";
        string entry=stat+a->username+" ["+roleStr+"]"+hasDoc;
        int idx=SendMessage(hVerifyList,LB_ADDSTRING,0,(LPARAM)entry.c_str());
        SendMessage(hVerifyList,LB_SETITEMDATA,idx,(LPARAM)i);
    }
}

void GUI::openSelectedDocument(){
    int sel=SendMessage(hVerifyList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select an account first.","Error",MB_OK|MB_ICONWARNING); return; }
    int accIdx=SendMessage(hVerifyList,LB_GETITEMDATA,sel,0);
    Account* a=*accounts.get(accIdx);
    if(a->documentPath.empty()){ MessageBox(hwndMain,"This user has not uploaded any document.","No Document",MB_OK|MB_ICONWARNING); return; }
    ShellExecute(NULL,"open",a->documentPath.c_str(),NULL,NULL,SW_SHOW);
}

void GUI::approveSelectedAccount(){
    int sel=SendMessage(hVerifyList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select an account to approve.","Error",MB_OK|MB_ICONWARNING); return; }
    int accIdx=SendMessage(hVerifyList,LB_GETITEMDATA,sel,0);
    Account* a=*accounts.get(accIdx);
    a->status=ACC_VERIFIED;
    storage->saveAccounts(accounts);
    populateVerifyList();
    string msg="Account '"+a->username+"' has been VERIFIED!";
    MessageBox(hwndMain,msg.c_str(),"Approved",MB_OK|MB_ICONINFORMATION);
}

void GUI::rejectSelectedAccount(){
    int sel=SendMessage(hVerifyList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select an account to reject.","Error",MB_OK|MB_ICONWARNING); return; }
    int accIdx=SendMessage(hVerifyList,LB_GETITEMDATA,sel,0);
    Account* a=*accounts.get(accIdx);
    a->status=ACC_REJECTED; a->documentPath="";
    storage->saveAccounts(accounts);
    populateVerifyList();
    string msg="Account '"+a->username+"' has been REJECTED. They must re-upload their document.";
    MessageBox(hwndMain,msg.c_str(),"Rejected",MB_OK|MB_ICONWARNING);
}

void GUI::populateList(){
    SendMessage(hwndList,LB_RESETCONTENT,0,0);
    // Sync Hash Table and BST with the current listings list
    hashTable.clear(); bst.clear();
    for(int i=0;i<listings.getSize();i++){ Listing* it=*listings.get(i); hashTable.insert(it->id,it); bst.insert(it); }

    int av=0,pend=0,sold=0;
    for(int i=0;i<listings.getSize();i++){
        Listing* item=*listings.get(i);
        if(item->status==L_STATUS_AVAILABLE) av++;
        else if(item->status==L_STATUS_PENDING) pend++;
        else sold++;
        bool show=false;
        if(currentUser->role==ROLE_ADMIN) show=true;
        else if(currentUser->role==ROLE_SELLER){ if(item->status==L_STATUS_AVAILABLE||item->ownerUsername==currentUser->username) show=true; }
        else if(currentUser->role==ROLE_BUYER){ if(item->status==L_STATUS_AVAILABLE) show=true; }
        if(show){
            string d=item->getDetails();
            int idx=SendMessage(hwndList,LB_ADDSTRING,0,(LPARAM)d.c_str());
            SendMessage(hwndList,LB_SETITEMDATA,idx,(LPARAM)item->id);
        }
    }
    string rep="Available: "+to_string_compat(av)+"\r\n";
    rep+="Pending:   "+to_string_compat(pend)+"\r\n";
    rep+="Sold:      "+to_string_compat(sold)+"\r\n";
    rep+="Orders:    "+to_string_compat(orderQueue.getSize())+"\r\n";
    rep+="Commission: ETB "+to_string_compat((int)totalCommission);
    SetWindowText(hReportBox,rep.c_str());
}

void GUI::addListing(){
    if(currentUser->status==ACC_REJECTED){ MessageBox(hwndMain,"Your account was REJECTED. Please re-upload your ID document.","Not Verified",MB_OK|MB_ICONWARNING); return; }
    char pr[256],lo[256],p1[256],p2[256];
    GetWindowText(hPrice,pr,256); GetWindowText(hLocation,lo,256);
    GetWindowText(hParam1,p1,256); GetWindowText(hParam2,p2,256);
    int type=SendMessage(hTypeCombo,CB_GETCURSEL,0,0);
    if(string(pr)==""||string(lo)==""){ MessageBox(hwndMain,"Price and Location required!","Error",MB_OK|MB_ICONERROR); return; }
    
    int nid=listings.getSize()>0?(*listings.get(listings.getSize()-1))->id+1:1;
    if(type==0){ 
        House* h=new House(); h->id=nid; h->price=atof(pr); h->location=lo; h->bedrooms=atoi(p1); h->size=atof(p2); h->status=L_STATUS_PENDING; h->ownerUsername=currentUser->username; 
        listings.add(h); bst.insert(h); hashTable.insert(h->id,h); 
    }
    else{ 
        if(g_pendingImg1=="" || g_pendingImg2==""){
            MessageBox(hwndMain,"Sellers must upload at least 2 images for car listings!","Missing Images",MB_OK|MB_ICONWARNING);
            return;
        }
        if(g_pendingOwnerDoc=="" || g_pendingBodyDoc==""){
            MessageBox(hwndMain,"Sellers must upload ownership and body documents!","Missing Documents",MB_OK|MB_ICONWARNING);
            return;
        }
        Car* c=new Car(); c->id=nid; c->price=atof(pr); c->location=lo; c->model=p1; c->condition=p2; 
        c->imgPath1 = g_pendingImg1; c->imgPath2 = g_pendingImg2;
        c->ownershipDocPath = g_pendingOwnerDoc; c->bodyDocPath = g_pendingBodyDoc;
        c->status=L_STATUS_PENDING; c->ownerUsername=currentUser->username; 
        listings.add(c); bst.insert(c); hashTable.insert(c->id,c); 
    }
    storage->saveListings(listings); populateList();
    
    // Reset car fields
    g_pendingImg1 = g_pendingImg2 = g_pendingOwnerDoc = g_pendingBodyDoc = "";
    SetWindowText(hLblImg1, "Car Image 1"); SetWindowText(hLblImg2, "Car Image 2");
    SetWindowText(hLblOwner, "Ownership Doc"); SetWindowText(hLblBody, "Body Doc");

    MessageBox(hwndMain,"Listing added! Pending admin approval.","Success",MB_OK|MB_ICONINFORMATION);
    SetWindowText(hPrice,""); SetWindowText(hLocation,""); SetWindowText(hParam1,""); SetWindowText(hParam2,"");
    showDashboard();
}

void GUI::buyListing(){
    if(currentUser->status==ACC_REJECTED){ MessageBox(hwndMain,"Your account was REJECTED. Please re-upload your ID document.","Not Verified",MB_OK|MB_ICONWARNING); return; }
    int sel=SendMessage(hwndList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select an item first.","Error",MB_OK|MB_ICONWARNING); return; }
    int lid=SendMessage(hwndList,LB_GETITEMDATA,sel,0);
    Listing* item=(Listing*)hashTable.search(lid);
    if(!item||item->status!=L_STATUS_AVAILABLE){ MessageBox(hwndMain,"Item not available.","Error",MB_OK|MB_ICONERROR); return; }
    orderQueue.enqueue(new Inquiry(item->id,currentUser->username));
    storage->saveOrders(orderQueue); populateList();
    MessageBox(hwndMain,"Order placed! Admin will process it.","Success",MB_OK|MB_ICONINFORMATION);
}

void GUI::approveListing(){
    int sel=SendMessage(hwndList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select a pending item.","Error",MB_OK|MB_ICONWARNING); return; }
    int lid=SendMessage(hwndList,LB_GETITEMDATA,sel,0);
    Listing* item=(Listing*)hashTable.search(lid);
    if(!item||item->status!=L_STATUS_PENDING){ MessageBox(hwndMain,"Item is not pending.","Error",MB_OK|MB_ICONERROR); return; }
    item->status=L_STATUS_AVAILABLE; storage->saveListings(listings); populateList();
    updateDetailPanel(item);
    MessageBox(hwndMain,"Listing approved and visible to buyers!","Success",MB_OK|MB_ICONINFORMATION);
}

void GUI::processOrder(){
    if(orderQueue.isEmpty()){ MessageBox(hwndMain,"No pending orders.","Info",MB_OK|MB_ICONINFORMATION); return; }
    Inquiry* inq=orderQueue.peek();
    Listing* item=(Listing*)hashTable.search(inq->listingId);
    if(!item){ delete orderQueue.dequeue(); storage->saveOrders(orderQueue); populateList(); return; }
    string msg="Buyer '"+inq->clientName+"' wants Listing ID "+to_string_compat(item->id)+"\nLocation: "+item->location+"\nPrice: ETB "+to_string_compat((int)item->price)+"\nApprove this sale?";
    if(MessageBox(hwndMain,msg.c_str(),"Process Order",MB_YESNO|MB_ICONQUESTION)==IDYES){
        double commission=item->price*COMMISSION_RATE;
        totalCommission+=commission;
        item->status=(item->type==TYPE_HOUSE)?L_STATUS_SOLD:L_STATUS_RENTED;
        storage->saveListings(listings);
        delete orderQueue.dequeue(); storage->saveOrders(orderQueue);
        populateList();
        string result="Sale Approved!\n\nSale Price:   ETB "+to_string_compat((int)item->price)+
                      "\nCommission (5%): ETB "+to_string_compat((int)commission)+
                      "\n\nTotal Commission Earned: ETB "+to_string_compat((int)totalCommission);
        MessageBox(hwndMain,result.c_str(),"Commission Calculated",MB_OK|MB_ICONINFORMATION);
    } else { delete orderQueue.dequeue(); storage->saveOrders(orderQueue); populateList(); }
}

void GUI::viewListingDetails(){
    if(!selectedListing) return;
    // For now, reuse the existing logic but keep it in the message box if they click "Show Contact"
    string msg = "Seller: " + selectedListing->ownerUsername + "\nLocation: " + selectedListing->location;
    MessageBox(hwndMain, msg.c_str(), "Contact Information", MB_OK|MB_ICONINFORMATION);
}

void GUI::updateDetailPanel(Listing* item){
    selectedListing = item;
    if(!item){
        ShowWindow(hDetailPanel, SW_HIDE); ShowWindow(hMainImgCtrl, SW_HIDE);
        ShowWindow(hTitleLbl, SW_HIDE); ShowWindow(hPriceLbl, SW_HIDE);
        ShowWindow(hStatusLbl, SW_HIDE); ShowWindow(hBtnDetails, SW_HIDE);
        ShowWindow(hBtnPayChapa, SW_HIDE); ShowWindow(hBtnApproveItem, SW_HIDE);
        return;
    }
    
    // Hide Admin/Seller overlapping panels
    ShowWindow(hLblType, SW_HIDE); ShowWindow(hTypeCombo, SW_HIDE);
    ShowWindow(hLblPrice, SW_HIDE); ShowWindow(hPrice, SW_HIDE);
    ShowWindow(hLblLoc, SW_HIDE); ShowWindow(hLocation, SW_HIDE);
    ShowWindow(hLblP1, SW_HIDE); ShowWindow(hParam1, SW_HIDE);
    ShowWindow(hLblP2, SW_HIDE); ShowWindow(hParam2, SW_HIDE);
    ShowWindow(hBtnAdd, SW_HIDE);
    ShowWindow(hLblImg1, SW_HIDE); ShowWindow(hBtnCarImg1, SW_HIDE);
    ShowWindow(hLblImg2, SW_HIDE); ShowWindow(hBtnCarImg2, SW_HIDE);
    ShowWindow(hLblOwner, SW_HIDE); ShowWindow(hBtnOwnerDoc, SW_HIDE);
    ShowWindow(hLblBody, SW_HIDE); ShowWindow(hBtnBodyDoc, SW_HIDE);
    ShowWindow(hReportTitle, SW_HIDE); ShowWindow(hReportBox, SW_HIDE);
    ShowWindow(hVerifyTitle, SW_HIDE); ShowWindow(hVerifyList, SW_HIDE);
    ShowWindow(hBtnOpenDoc, SW_HIDE); ShowWindow(hBtnApproveAcc, SW_HIDE); ShowWindow(hBtnRejectAcc, SW_HIDE);

    string title = (item->type == TYPE_HOUSE) ? "Modern House" : ((Car*)item)->model;
    string price = "ETB " + to_string_compat((int)item->price);
    
    SetWindowText(hTitleLbl, title.c_str());
    SetWindowText(hPriceLbl, price.c_str());
    
    string stat = "STATUS: ";
    if(item->status == L_STATUS_PENDING) stat += "PENDING";
    else if(item->status == L_STATUS_AVAILABLE) stat += "AVAILABLE";
    else if(item->status == L_STATUS_SOLD) stat += "SOLD";
    else if(item->status == L_STATUS_RENTED) stat += "RENTED";
    SetWindowText(hStatusLbl, stat.c_str());

    // Force detail controls to the top of Z-order to prevent them being hidden
    ShowWindow(hDetailPanel, SW_SHOW);
    ShowWindow(hMainImgCtrl, SW_SHOW);
    ShowWindow(hTitleLbl, SW_SHOW);
    ShowWindow(hPriceLbl, SW_SHOW);
    ShowWindow(hStatusLbl, SW_SHOW);
    ShowWindow(hBtnDetails, SW_SHOW);
    
    // Set Detail Panel at bottom and others at top
    SetWindowPos(hDetailPanel, HWND_BOTTOM, 0,0,0,0, SWP_NOMOVE|SWP_NOSIZE);
    BringWindowToTop(hMainImgCtrl);
    BringWindowToTop(hTitleLbl);
    BringWindowToTop(hPriceLbl);
    BringWindowToTop(hStatusLbl);
    BringWindowToTop(hBtnDetails);
    
    if(currentUser->role == ROLE_BUYER && (item->status == L_STATUS_AVAILABLE)){
        ShowWindow(hBtnPayChapa, SW_SHOW);
        BringWindowToTop(hBtnPayChapa);
    } else {
        ShowWindow(hBtnPayChapa, SW_HIDE);
    }

    // Admins can approve pending items directly from the detail panel
    if(currentUser->role == ROLE_ADMIN && item->status == L_STATUS_PENDING){
        ShowWindow(hBtnApproveItem, SW_SHOW);
        BringWindowToTop(hBtnApproveItem);
    } else {
        ShowWindow(hBtnApproveItem, SW_HIDE);
    }

    // Load and display image
    string imgPath = "";
    if(item->type == TYPE_CAR){ imgPath = ((Car*)item)->imgPath1; }
    
    if(!imgPath.empty()){
        // Convert string to wstring for GDI+
        int len = MultiByteToWideChar(CP_UTF8, 0, imgPath.c_str(), -1, NULL, 0);
        wchar_t* wpath = new wchar_t[len];
        MultiByteToWideChar(CP_UTF8, 0, imgPath.c_str(), -1, wpath, len);
        
        Bitmap bmp(wpath);
        delete[] wpath;
        
        HBITMAP hBmp;
        bmp.GetHBITMAP(Color(255,255,255), &hBmp);
        SendMessage(hMainImgCtrl, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hBmp);
    } else {
        SendMessage(hMainImgCtrl, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)NULL);
    }
}

void GUI::payWithChapa(){
    int sel=SendMessage(hwndList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select an item to pay for.","Error",MB_OK|MB_ICONWARNING); return; }
    int lid=SendMessage(hwndList,LB_GETITEMDATA,sel,0);
    Listing* item=(Listing*)hashTable.search(lid);
    if(!item){ return; }
    
    // Use local mock page with absolute path for browser compatibility
    char path[MAX_PATH];
    GetModuleFileName(NULL, path, MAX_PATH);
    string fullPath = string(path);
    string dir = fullPath.substr(0, fullPath.find_last_of("\\/"));
    
    // Replace backslashes with forward slashes for file:/// URI
    for(size_t i=0; i<dir.length(); ++i) if(dir[i] == '\\') dir[i] = '/';
    
    string url = "file:///" + dir + "/chapa_mock.html?id=" + to_string_compat(item->id) + "&amount=" + to_string_compat((int)item->price);
    
    ShellExecute(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
    MessageBox(hwndMain, "Redirecting to Secure Payment Gateway...", "Chapa Payment", MB_OK|MB_ICONINFORMATION);
}

void GUI::deleteSelectedListing(){
    int sel=SendMessage(hwndList,LB_GETCURSEL,0,0);
    if(sel==LB_ERR){ MessageBox(hwndMain,"Select an item to delete.","Error",MB_OK|MB_ICONWARNING); return; }
    int lid=SendMessage(hwndList,LB_GETITEMDATA,sel,0);
    for(int i=0;i<listings.getSize();i++){ Listing* it=*listings.get(i); if(it->id==lid){ hashTable.remove(lid); listings.remove(i); break; } }
    bst.clear(); for(int i=0;i<listings.getSize();i++) bst.insert(*listings.get(i));
    storage->saveListings(listings); populateList();
    MessageBox(hwndMain,"Listing deleted!","Success",MB_OK|MB_ICONINFORMATION);
}

LRESULT CALLBACK GUI::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam){
    switch(uMsg){
    case WM_CREATE: {
        int SB=SIDEBAR_W;
        int LX=LOGIN_HALF_W+80; // Login X
        // Logo panel
        g_GUI->hLogoControl=CreateWindow("STATIC","",WS_CHILD|SS_BITMAP|SS_REALSIZEIMAGE,0,0,LOGIN_HALF_W,680,hwnd,NULL,g_GUI->hInstance,NULL);
        if(g_GUI->hLogoImage) SendMessage(g_GUI->hLogoControl,STM_SETIMAGE,IMAGE_BITMAP,(LPARAM)g_GUI->hLogoImage);

        // LOGIN (Half-Half)
        g_GUI->hLoginTitle=CreateWindow("STATIC","Welcome Back",WS_CHILD|SS_CENTER,LX,140,360,40,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hLoginSubtitle=CreateWindow("STATIC","Manage your listings with ease",WS_CHILD|SS_CENTER,LX,185,360,22,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hUserLabel=CreateWindow("STATIC","Username",WS_CHILD,LX+30,225,300,20,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hUserEdit=CreateWindow("EDIT","",WS_CHILD|WS_BORDER,LX+30,248,300,32,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hPassLabel=CreateWindow("STATIC","Password",WS_CHILD,LX+30,295,300,20,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hPassEdit=CreateWindow("EDIT","",WS_CHILD|WS_BORDER|ES_PASSWORD,LX+30,318,300,32,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnLogin=CreateWindow("BUTTON","Sign In",WS_CHILD|BS_OWNERDRAW,LX+30,370,300,42,hwnd,(HMENU)ID_BTN_LOGIN,g_GUI->hInstance,NULL);
        g_GUI->hBtnGoToRegister=CreateWindow("BUTTON","Create an Account",WS_CHILD|BS_OWNERDRAW,LX+30,425,300,34,hwnd,(HMENU)ID_BTN_GOTO_REG,g_GUI->hInstance,NULL);

        // REGISTER (Half-Half)
        g_GUI->hRegTitle=CreateWindow("STATIC","Join Now",WS_CHILD|SS_CENTER,LX,80,360,40,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegSubtitle=CreateWindow("STATIC","Start your brokerage journey",WS_CHILD|SS_CENTER,LX,122,360,20,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegUserLabel=CreateWindow("STATIC","Username",WS_CHILD,LX+30,152,300,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegUserEdit=CreateWindow("EDIT","",WS_CHILD|WS_BORDER,LX+30,172,300,30,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegPassLabel=CreateWindow("STATIC","Password",WS_CHILD,LX+30,210,300,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegPassEdit=CreateWindow("EDIT","",WS_CHILD|WS_BORDER|ES_PASSWORD,LX+30,230,300,30,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegRoleLabel=CreateWindow("STATIC","Your Role",WS_CHILD,LX+30,268,300,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hRegRoleCombo=CreateWindow("COMBOBOX",NULL,WS_CHILD|CBS_DROPDOWNLIST,LX+30,288,300,100,hwnd,(HMENU)ID_COMBO_ROLE,g_GUI->hInstance,NULL);
        SendMessage(g_GUI->hRegRoleCombo,CB_ADDSTRING,0,(LPARAM)"  Buyer"); SendMessage(g_GUI->hRegRoleCombo,CB_ADDSTRING,0,(LPARAM)"  Seller");
        g_GUI->hDocStatusLabel=CreateWindow("STATIC","No file attached",WS_CHILD,LX+30,335,300,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnUploadDoc=CreateWindow("BUTTON","Attach ID Document",WS_CHILD|BS_OWNERDRAW,LX+30,355,300,32,hwnd,(HMENU)ID_BTN_UPLOAD,g_GUI->hInstance,NULL);
        g_GUI->hBtnRegister=CreateWindow("BUTTON","Register Account",WS_CHILD|BS_OWNERDRAW,LX+30,405,300,42,hwnd,(HMENU)ID_BTN_REGISTER,g_GUI->hInstance,NULL);
        g_GUI->hBtnBackToLogin=CreateWindow("BUTTON","Back to Login",WS_CHILD|BS_OWNERDRAW,LX+30,458,300,30,hwnd,(HMENU)ID_BTN_BACK_LOGIN,g_GUI->hInstance,NULL);

        // DASHBOARD
        g_GUI->hDashTitle=CreateWindow("STATIC","  Broker Portal",WS_CHILD,SB+15,12,400,35,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hUserWelcome=CreateWindow("STATIC","",WS_CHILD,SB+450,18,350,25,hwnd,NULL,g_GUI->hInstance,NULL);

        // SIDEBAR
        g_GUI->hBtnBuy    =CreateWindow("BUTTON","Marketplace",       WS_CHILD|BS_OWNERDRAW,0,80 ,SB,48,hwnd,(HMENU)ID_BTN_BUY    ,g_GUI->hInstance,NULL);
        g_GUI->hBtnSort   =CreateWindow("BUTTON","Sort Assets",       WS_CHILD|BS_OWNERDRAW,0,136,SB,48,hwnd,(HMENU)ID_BTN_SORT   ,g_GUI->hInstance,NULL);
        g_GUI->hBtnApprove=CreateWindow("BUTTON","Approve Listing",   WS_CHILD|BS_OWNERDRAW,0,192,SB,48,hwnd,(HMENU)ID_BTN_APPROVE ,g_GUI->hInstance,NULL);
        g_GUI->hBtnDelete =CreateWindow("BUTTON","Delete Entry",      WS_CHILD|BS_OWNERDRAW,0,248,SB,48,hwnd,(HMENU)ID_BTN_DELETE ,g_GUI->hInstance,NULL);
        g_GUI->hBtnProcess=CreateWindow("BUTTON","Orders",            WS_CHILD|BS_OWNERDRAW,0,304,SB,48,hwnd,(HMENU)ID_BTN_PROCESS,g_GUI->hInstance,NULL);
        g_GUI->hBtnLogout =CreateWindow("BUTTON","Sign Out",          WS_CHILD|BS_OWNERDRAW,0,590,SB,48,hwnd,(HMENU)ID_BTN_LOGOUT ,g_GUI->hInstance,NULL);


        // CENTER Listbox
        g_GUI->hwndList=CreateWindow("LISTBOX",NULL,
            WS_CHILD|WS_VSCROLL|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,
            SB+20,80,480,360,hwnd,(HMENU)ID_LISTBOX,g_GUI->hInstance,NULL);
        SendMessage(g_GUI->hwndList,LB_SETITEMHEIGHT,0,(LPARAM)CARD_H);

        // RIGHT Panel
        int RX=SB+520;
        g_GUI->hLblType=CreateWindow("STATIC","Category",WS_CHILD,RX,80,240,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hTypeCombo=CreateWindow("COMBOBOX",NULL,WS_CHILD|CBS_DROPDOWNLIST,RX,100,240,100,hwnd,(HMENU)ID_COMBO_TYPE,g_GUI->hInstance,NULL);
        SendMessage(g_GUI->hTypeCombo,CB_ADDSTRING,0,(LPARAM)"House"); SendMessage(g_GUI->hTypeCombo,CB_ADDSTRING,0,(LPARAM)"Car"); SendMessage(g_GUI->hTypeCombo,CB_SETCURSEL,0,0);
        g_GUI->hLblPrice=CreateWindow("STATIC","Price",WS_CHILD,RX,140,240,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hPrice=CreateWindow("EDIT","",WS_CHILD|WS_BORDER,RX,160,240,30,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hLblLoc=CreateWindow("STATIC","Location",WS_CHILD,RX,200,240,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hLocation=CreateWindow("EDIT","",WS_CHILD|WS_BORDER,RX,220,240,30,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hLblP1=CreateWindow("STATIC","Details 1",WS_CHILD,RX,260,240,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hParam1=CreateWindow("EDIT","",WS_CHILD|WS_BORDER,RX,280,240,30,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hLblP2=CreateWindow("STATIC","Details 2",WS_CHILD,RX,320,240,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hParam2=CreateWindow("EDIT","",WS_CHILD|WS_BORDER,RX,340,240,30,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnAdd=CreateWindow("BUTTON","Add to Market",WS_CHILD|BS_OWNERDRAW,RX,385,240,38,hwnd,(HMENU)ID_BTN_ADD,g_GUI->hInstance,NULL);

        // Reports
        g_GUI->hReportTitle=CreateWindow("STATIC","Statistics",WS_CHILD,RX,440,240,22,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hReportBox=CreateWindow("EDIT","",WS_CHILD|WS_BORDER|ES_MULTILINE|ES_READONLY,RX,465,240,130,hwnd,NULL,g_GUI->hInstance,NULL);

        // Admin verification
        g_GUI->hVerifyTitle=CreateWindow("STATIC","User Verifications",WS_CHILD,SB+20,460,300,22,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hVerifyList=CreateWindow("LISTBOX",NULL,WS_CHILD|WS_BORDER|WS_VSCROLL|LBS_NOTIFY,SB+20,485,350,140,hwnd,(HMENU)ID_VERIFY_LIST,g_GUI->hInstance,NULL);
        g_GUI->hBtnOpenDoc  =CreateWindow("BUTTON","View ID",    WS_CHILD|BS_OWNERDRAW,SB+385,485,110,34,hwnd,(HMENU)ID_BTN_OPEN_DOC  ,g_GUI->hInstance,NULL);
        g_GUI->hBtnApproveAcc=CreateWindow("BUTTON","Approve",    WS_CHILD|BS_OWNERDRAW,SB+385,530,110,34,hwnd,(HMENU)ID_BTN_APPROVE_ACC,g_GUI->hInstance,NULL);
        g_GUI->hBtnRejectAcc =CreateWindow("BUTTON","Reject",     WS_CHILD|BS_OWNERDRAW,SB+385,575,110,34,hwnd,(HMENU)ID_BTN_REJECT_ACC ,g_GUI->hInstance,NULL);

        // Car Specific Form Controls (Stacked under Details 2)
        int CX = RX;
        g_GUI->hLblImg1 = CreateWindow("STATIC","Car Image 1",WS_CHILD,CX,380,115,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnCarImg1 = CreateWindow("BUTTON","Upload",WS_CHILD|BS_OWNERDRAW,CX,400,115,28,hwnd,(HMENU)ID_BTN_CAR_IMG1,g_GUI->hInstance,NULL);
        g_GUI->hLblImg2 = CreateWindow("STATIC","Car Image 2",WS_CHILD,CX+125,380,115,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnCarImg2 = CreateWindow("BUTTON","Upload",WS_CHILD|BS_OWNERDRAW,CX+125,400,115,28,hwnd,(HMENU)ID_BTN_CAR_IMG2,g_GUI->hInstance,NULL);
        
        g_GUI->hLblOwner = CreateWindow("STATIC","Ownership Doc",WS_CHILD,CX,435,115,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnOwnerDoc = CreateWindow("BUTTON","Upload",WS_CHILD|BS_OWNERDRAW,CX,455,115,28,hwnd,(HMENU)ID_BTN_OWNER_DOC,g_GUI->hInstance,NULL);
        g_GUI->hLblBody = CreateWindow("STATIC","Body Doc",WS_CHILD,CX+125,435,115,18,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnBodyDoc = CreateWindow("BUTTON","Upload",WS_CHILD|BS_OWNERDRAW,CX+125,455,115,28,hwnd,(HMENU)ID_BTN_BODY_DOC,g_GUI->hInstance,NULL);

        // Reposition Add button lower if car
        SetWindowPos(g_GUI->hBtnAdd, NULL, RX, 495, 240, 38, SWP_NOZORDER);

        g_GUI->hDetailPanel = CreateWindow("STATIC","",WS_CHILD|WS_CLIPSIBLINGS,RX,80,240,550,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hMainImgCtrl = CreateWindow("STATIC","",WS_CHILD|WS_BORDER|SS_BITMAP,RX,100,240,160,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hTitleLbl    = CreateWindow("STATIC","Select an item",WS_CHILD,RX,270,240,40,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hPriceLbl    = CreateWindow("STATIC","",WS_CHILD,RX,315,240,25,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hStatusLbl    = CreateWindow("STATIC","",WS_CHILD,RX,335,240,20,hwnd,NULL,g_GUI->hInstance,NULL);
        g_GUI->hBtnDetails  = CreateWindow("BUTTON","View Details",WS_CHILD|BS_OWNERDRAW,RX,360,240,40,hwnd,(HMENU)ID_BTN_DETAILS,g_GUI->hInstance,NULL);
        g_GUI->hContactBtn = g_GUI->hBtnDetails;
        g_GUI->hBtnPayChapa = CreateWindow("BUTTON","Pay with Chapa",WS_CHILD|BS_OWNERDRAW,RX,410,240,40,hwnd,(HMENU)ID_BTN_PAY_CHAPA,g_GUI->hInstance,NULL);
        g_GUI->hBtnApproveItem = CreateWindow("BUTTON","Approve Listing",WS_CHILD|BS_OWNERDRAW,RX,410,240,40,hwnd,(HMENU)ID_BTN_APPROVE,g_GUI->hInstance,NULL);

        // Styling
        HWND fn[]={g_GUI->hUserLabel,g_GUI->hUserEdit,g_GUI->hPassLabel,g_GUI->hPassEdit,g_GUI->hBtnLogin,g_GUI->hBtnGoToRegister,
            g_GUI->hRegUserLabel,g_GUI->hRegUserEdit,g_GUI->hRegPassLabel,g_GUI->hRegPassEdit,g_GUI->hRegRoleLabel,g_GUI->hRegRoleCombo,
            g_GUI->hDocStatusLabel,g_GUI->hBtnUploadDoc,g_GUI->hBtnRegister,g_GUI->hBtnBackToLogin,
            g_GUI->hUserWelcome,g_GUI->hwndList,g_GUI->hTypeCombo,g_GUI->hPrice,g_GUI->hLocation,
            g_GUI->hParam1,g_GUI->hParam2,g_GUI->hLblType,g_GUI->hLblPrice,g_GUI->hLblLoc,g_GUI->hLblP1,g_GUI->hLblP2,
            g_GUI->hBtnAdd,g_GUI->hReportTitle,g_GUI->hReportBox,g_GUI->hLoginSubtitle,g_GUI->hRegSubtitle,
            g_GUI->hVerifyTitle,g_GUI->hVerifyList,g_GUI->hBtnOpenDoc,g_GUI->hBtnApproveAcc,g_GUI->hBtnRejectAcc,
            g_GUI->hLblImg1,g_GUI->hBtnCarImg1,g_GUI->hLblImg2,g_GUI->hBtnCarImg2,g_GUI->hLblOwner,g_GUI->hBtnOwnerDoc,g_GUI->hLblBody,g_GUI->hBtnBodyDoc,
            g_GUI->hBtnDetails,g_GUI->hBtnPayChapa, g_GUI->hTitleLbl, g_GUI->hPriceLbl, g_GUI->hContactBtn};
        for(int i=0;i<(int)(sizeof(fn)/sizeof(HWND));i++) SendMessage(fn[i],WM_SETFONT,(WPARAM)g_GUI->hFontNormal,TRUE);
        SendMessage(g_GUI->hLoginTitle,WM_SETFONT,(WPARAM)g_GUI->hFontTitle,TRUE);
        SendMessage(g_GUI->hRegTitle,WM_SETFONT,(WPARAM)g_GUI->hFontTitle,TRUE);
        SendMessage(g_GUI->hDashTitle,WM_SETFONT,(WPARAM)g_GUI->hFontBold,TRUE);
        g_GUI->showLogin();
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc=BeginPaint(hwnd,&ps);
        RECT rc; GetClientRect(hwnd,&rc);
        if(g_GUI->currentState==STATE_DASHBOARD) g_GUI->paintBackground(hwnd,hdc);
        else {
            RECT left={0,0,LOGIN_HALF_W,rc.bottom}; FillRect(hdc,&left,CreateSolidBrush(RGB(255,255,255)));
            RECT right={LOGIN_HALF_W,0,rc.right,rc.bottom}; FillRect(hdc,&right,CreateSolidBrush(RGB(255,255,255)));
        }
        EndPaint(hwnd,&ps); return 0;
    }
    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis=(LPDRAWITEMSTRUCT)lParam;
        int id=dis->CtlID;
        // Sidebar buttons
        if(id==ID_BTN_BUY)     g_GUI->drawSidebarButton(dis,"  Marketplace");
        else if(id==ID_BTN_SORT)     g_GUI->drawSidebarButton(dis,"  Sort Assets");
        else if(id==ID_BTN_APPROVE)  g_GUI->drawSidebarButton(dis,"  Verify Listing");
        else if(id==ID_BTN_DELETE)   g_GUI->drawSidebarButton(dis,"  Remove Entry");
        else if(id==ID_BTN_PROCESS)  g_GUI->drawSidebarButton(dis,"  Sales Queue");
        else if(id==ID_BTN_LOGOUT)   g_GUI->drawSidebarButton(dis,"  Sign Out");
        // Modernized Main Buttons
        else if(id==ID_BTN_LOGIN)    g_GUI->drawCustomButton(dis, "Sign In", ACCENT_CLR);
        else if(id==ID_BTN_GOTO_REG) g_GUI->drawCustomButton(dis, "Create Account", RGB(100, 116, 139));
        else if(id==ID_BTN_REGISTER) g_GUI->drawCustomButton(dis, "Sign Up", ACCENT_CLR);
        else if(id==ID_BTN_BACK_LOGIN) g_GUI->drawCustomButton(dis, "Back to Login", RGB(100, 116, 139));
        else if(id==ID_BTN_UPLOAD)   g_GUI->drawCustomButton(dis, "Attach Document", RGB(71, 85, 105));
        else if(id==ID_BTN_ADD)      g_GUI->drawCustomButton(dis, "Add to Marketplace", ACCENT_CLR);
        else if(id==ID_BTN_OPEN_DOC) g_GUI->drawCustomButton(dis, "View ID", RGB(71, 85, 105));
        else if(id==ID_BTN_APPROVE_ACC) g_GUI->drawCustomButton(dis, "Approve", GREEN_CLR);
        else if(id==ID_BTN_REJECT_ACC) g_GUI->drawCustomButton(dis, "Reject", RED_CLR);
        else if(id==ID_BTN_CAR_IMG1 || id==ID_BTN_CAR_IMG2 || id==ID_BTN_OWNER_DOC || id==ID_BTN_BODY_DOC) g_GUI->drawCustomButton(dis, "Upload", RGB(71, 85, 105));
        else if(id==ID_BTN_DETAILS) g_GUI->drawCustomButton(dis, "View Details", ACCENT_CLR);
        else if(id==ID_BTN_PAY_CHAPA) g_GUI->drawCustomButton(dis, "Pay with Chapa", GREEN_CLR);
        // Clean Listing Cards
        else if(id==ID_LISTBOX && dis->itemID!=(UINT)-1){
            HDC dc=dis->hDC; RECT r=dis->rcItem;
            int lid=SendMessage(g_GUI->hwndList,LB_GETITEMDATA,dis->itemID,0);
            Listing* item=(Listing*)g_GUI->hashTable.search(lid);
            COLORREF cardBg=(dis->itemState&ODS_SELECTED)?RGB(255, 255, 255):RGB(255, 255, 255);
            HBRUSH cbr=CreateSolidBrush(cardBg); 
            RECT cardRect = {r.left+5, r.top+5, r.right-5, r.bottom-5};
            FillRect(dc,&r,CreateSolidBrush(BG_CLR)); // Background
            FillRect(dc,&cardRect,cbr); DeleteObject(cbr);
            
            COLORREF sc=ACCENT_CLR;
            if(item&&item->status==L_STATUS_PENDING) sc=ORANGE_CLR;
            else if(item&&(item->status==L_STATUS_SOLD||item->status==L_STATUS_RENTED)) sc=RED_CLR;
            else if(item&&item->status==L_STATUS_AVAILABLE) sc=GREEN_CLR;

            if(item){
                SetBkMode(dc,TRANSPARENT);
                string typeStr=(item->type==TYPE_HOUSE)?"HOUSE":"CAR";
                string stat=(item->status==L_STATUS_PENDING)?"PENDING":(item->status==L_STATUS_SOLD||item->status==L_STATUS_RENTED)?"SOLD":"AVAILABLE";
                string priceStr="ETB "+to_string_compat((int)item->price);
                
                // Draw Category Tag
                RECT tag = {cardRect.left+10, cardRect.top+10, cardRect.left+70, cardRect.top+30};
                HBRUSH tbr = CreateSolidBrush(item->type==TYPE_HOUSE ? RGB(37, 99, 235) : RGB(147, 51, 234));
                FillRect(dc, &tag, tbr); DeleteObject(tbr);
                SetTextColor(dc, RGB(255,255,255)); SelectObject(dc, g_GUI->hFontSmall);
                DrawText(dc, typeStr.c_str(), -1, &tag, DT_CENTER|DT_VCENTER|DT_SINGLELINE);

                SelectObject(dc,g_GUI->hFontBold); SetTextColor(dc,RGB(15, 23, 42));
                RECT lr={cardRect.left+80,cardRect.top+10,cardRect.right-120,cardRect.top+35};
                DrawText(dc,priceStr.c_str(),-1,&lr,DT_LEFT|DT_SINGLELINE);
                
                SelectObject(dc,g_GUI->hFontNormal); SetTextColor(dc,RGB(100, 116, 139));
                RECT locr={cardRect.left+10,cardRect.top+40,cardRect.right-120,cardRect.top+65};
                string modelStr = (item->type==TYPE_CAR) ? ((Car*)item)->model + " • " : "";
                DrawText(dc,(modelStr + item->location).c_str(),-1,&locr,DT_LEFT|DT_SINGLELINE);
                
                // Badge
                SelectObject(dc,g_GUI->hFontSmall); SetTextColor(dc, sc);
                RECT br={cardRect.right-100,cardRect.top,cardRect.right-20,cardRect.bottom};
                DrawText(dc,stat.c_str(),-1,&br,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            }
        }
        return TRUE;
    }
    case WM_MEASUREITEM: {
        ((LPMEASUREITEMSTRUCT)lParam)->itemHeight=CARD_H; return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc=(HDC)wParam; HWND ctrl=(HWND)lParam;
        SetBkMode(hdc,TRANSPARENT);
        if(ctrl==g_GUI->hDashTitle||ctrl==g_GUI->hUserWelcome){ 
            SetTextColor(hdc,RGB(248, 250, 252)); 
            return (LRESULT)g_GUI->hHeaderBrush; 
        }
        if(ctrl==g_GUI->hLoginTitle||ctrl==g_GUI->hLoginSubtitle||ctrl==g_GUI->hRegTitle||ctrl==g_GUI->hRegSubtitle){
            SetTextColor(hdc,(ctrl==g_GUI->hLoginTitle||ctrl==g_GUI->hRegTitle)?RGB(15, 23, 42):RGB(100, 116, 139));
            return (LRESULT)CreateSolidBrush(RGB(255,255,255));
        }
        SetTextColor(hdc, RGB(71, 85, 105));
        return (LRESULT)g_GUI->hBgBrush;
    }
    case WM_CTLCOLOREDIT: {
        HDC hdc=(HDC)wParam; SetBkColor(hdc,RGB(255,255,255)); SetTextColor(hdc,RGB(15, 23, 42));
        return (LRESULT)CreateSolidBrush(RGB(255,255,255));
    }
    case WM_COMMAND: {
        int id=LOWORD(wParam);
        switch(id){
            case ID_BTN_LOGIN:       g_GUI->attemptLogin(); break;
            case ID_BTN_LOGOUT:      g_GUI->logout(); break;
            case ID_BTN_GOTO_REG:    g_GUI->currentState=STATE_REGISTER; g_GUI->showRegister(); InvalidateRect(hwnd,NULL,TRUE); break;
            case ID_BTN_BACK_LOGIN:  g_GUI->currentState=STATE_LOGIN; g_GUI->showLogin(); InvalidateRect(hwnd,NULL,TRUE); break;
            case ID_BTN_REGISTER:    g_GUI->attemptRegister(); break;
            case ID_BTN_UPLOAD:      g_GUI->uploadDocument(); break;
            case ID_BTN_ADD:         g_GUI->addListing(); break;
            case ID_BTN_DELETE:      g_GUI->deleteSelectedListing(); break;
            case ID_BTN_BUY:
                if(g_GUI->currentUser->role == ROLE_SELLER) g_GUI->showDashboard();
                else g_GUI->buyListing();
                break;
            case ID_BTN_APPROVE:
                if(g_GUI->currentUser->role == ROLE_ADMIN) g_GUI->showDashboard();
                else g_GUI->approveListing(); 
                break;
            case ID_BTN_PROCESS:     g_GUI->processOrder(); break;
            case ID_BTN_OPEN_DOC:    g_GUI->openSelectedDocument(); break;
            case ID_BTN_APPROVE_ACC: g_GUI->approveSelectedAccount(); break;
            case ID_BTN_REJECT_ACC:  g_GUI->rejectSelectedAccount(); break;
            case ID_BTN_CAR_IMG1:
            case ID_BTN_CAR_IMG2:
            case ID_BTN_OWNER_DOC:
            case ID_BTN_BODY_DOC:    g_GUI->uploadCarFile(id); break;
            case ID_BTN_DETAILS:     g_GUI->viewListingDetails(); break;
            case ID_BTN_PAY_CHAPA:   g_GUI->payWithChapa(); break;
            case ID_LISTBOX:
                if(HIWORD(wParam)==LBN_SELCHANGE){
                    int sel=SendMessage(g_GUI->hwndList,LB_GETCURSEL,0,0);
                    if(sel!=LB_ERR){
                        int lid=SendMessage(g_GUI->hwndList,LB_GETITEMDATA,sel,0);
                        Listing* item=(Listing*)g_GUI->hashTable.search(lid);
                        g_GUI->updateDetailPanel(item);
                    }
                }
                break;
            case ID_COMBO_TYPE:
                if(HIWORD(wParam)==CBN_SELCHANGE) g_GUI->showDashboard();
                break;
            case ID_BTN_SORT:
                Algorithms::bubbleSortByPrice(g_GUI->listings);
                g_GUI->populateList();
                MessageBox(hwnd,"Sorted by price!","Sorted",MB_OK|MB_ICONINFORMATION);
                break;
        }
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd,uMsg,wParam,lParam);
}
