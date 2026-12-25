/* 轻栏 - 本机倍率检查 (C) 2026 umln，AGPL-3.0。只允许回环地址和只读请求。 */
#pragma once
#include <wctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <shlobj.h>
#include "cjson/cJSON.h"
#define QLEN(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define QROWS 48
#define QNAME 164
#define QMAX_BODY (12u*1024u*1024u)
enum { Q_OFF, Q_IDLE, Q_GREEN, Q_UNKNOWN, Q_OTHER, Q_WAIT };
typedef struct {
    wchar_t name[QNAME],via[84],rate[14];
    int kind,count,selected;
} QRow;
typedef struct {
    int state,all,low,active,risk,selected,n,extra;
    wchar_t mode[16],reason[86],title[62];
    QRow rows[QROWS];
    SYSTEMTIME at;
} QReport;
typedef struct { INTERNET_PORT port; wchar_t key[2080]; } QConfig;
static void q_off(QReport *q,const wchar_t *msg){
    ZeroMemory(q,sizeof *q);
    lstrcpynW(q->title,L"暂时无法确认倍率",QLEN(q->title));
    lstrcpynW(q->reason,msg,QLEN(q->reason));
}
static int q_digit(wchar_t c){return c>=L'0'&&c<=L'9';}
static int q_az(wchar_t c){return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z');}
static int q_x(wchar_t c){return c==L'x'||c==L'X'||c==L'×'||c==L'倍';}
static const wchar_t *q_ws(const wchar_t *p){while(*p==L' '||*p==L'\t'||*p==0x3000)++p;return p;}
static int q_tag(const wchar_t *s,wchar_t *rate){
    /* A green mark requires an explicit [0.3x] tag. Contradictions never turn green. */
    int low=0,other=0,strict=0;
    if(rate)rate[0]=0;
    if(!s||!*s||wcslen(s)>1024)return Q_UNKNOWN;
    for (const wchar_t *p=s;*p;){
        if(!q_digit(*p)){++p;continue;}
        const wchar_t *begin=p,*b,*end,*a;
        while(q_digit(*p))++p;
        if(*p==L'.'&&q_digit(p[1])){p++;while(q_digit(*p))p++;}
        if((begin>s&&begin[-1]==L'.')||*p==L'.')continue;
        b=begin;while(b>s&&(b[-1]==' '||b[-1]=='\t'||b[-1]==0x3000))--b;
        a=q_ws(p);
        int suffix=q_x(*a)&&!q_az(a[1])&&!q_digit(a[1]);
        int bracket=b>s&&(b[-1]=='['||b[-1]==L'【');
        int numeric=bracket&&(*a==L']'||*a==L'】');
        int prefix=b>s&&q_x(b[-1])&&(b-1==s||(!q_az(b[-2])&&!q_digit(b[-2])));
        const wchar_t *k=b;
        if(k>s&&(k[-1]==L':'||k[-1]==L'：')){--k;while(k>s&&k[-1]==' ')--k;}
        int hasRate=k-s>=2&&k[-2]==L'倍'&&k[-1]==L'率';
        if(!suffix&&!prefix&&!numeric&&!hasRate)continue;
        end=p;
        if(wmemchr(begin,'.',p-begin))while(end>begin&&end[-1]=='0')--end;
        if(end-begin==3 && !wcsncmp(begin,L"0.3",3)){
            low=1;
            if(bracket&&suffix){
                const wchar_t *closing=q_ws(a+1);
                if((b[-1]=='['&&*closing==']')||(b[-1]==L'【'&&*closing==L'】'))strict=1;
            }
        }else{
            if(end>begin&&end[-1]=='.')--end;
            if(rate&&!other&&end-begin>0&&end-begin<=8){
                int n=(int)(end-begin); wmemcpy(rate,begin,n);rate[n]=L'x';rate[n+1]=0;
            }
            other++;
        }
    }
    if(other&&low){if(rate)rate[0]=0;return Q_UNKNOWN;}
    if(other){if(rate&&(other>1||!rate[0]))lstrcpyW(rate,L"非 0.3x");return Q_OTHER;}
    if(strict&&low){if(rate)lstrcpyW(rate,L"0.3x");return Q_GREEN;}
    return Q_UNKNOWN;
}
static int q_decode(const char *s,wchar_t *out,int cap){
    if(!s||!*s||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,out,cap)){
        lstrcpynW(out,L"无法解析名称",cap);return 0;
    }
    for (wchar_t *p=out;*p;++p) if(*p<32||(*p>=0x202a&&*p<=0x202e)||(*p>=0x2066&&*p<=0x2069)||*p==0x7f)*p=L' ';
    return 1;
}
static cJSON *q_get(const cJSON *j,const char *name){return j?cJSON_GetObjectItemCaseSensitive(j,name):NULL;}
static const char *q_str(const cJSON *j,const char *key){
    cJSON *v=q_get(j,key);return cJSON_IsString(v)&&v->valuestring ? v->valuestring : "";
}
static int q_is(const cJSON *j,const char *type){return !_stricmp(q_str(j,"type"),type);}
static int q_group(const cJSON *p){
    return p&&(cJSON_IsArray(q_get(p,"all"))||cJSON_IsString(q_get(p,"now"))||q_is(p,"Selector")||
        q_is(p,"Fallback")||q_is(p,"URLTest")||q_is(p,"LoadBalance")||q_is(p,"Relay"));
}
static int q_free(const char *s,const cJSON *p){
    return !strcmp(s,"DIRECT")||!strcmp(s,"REJECT")||!strcmp(s,"PASS")||!strcmp(s,"COMPATIBLE")||
        !strcmp(s,"REJECT-DROP")||!strcmp(s,"PASS-RULE")||q_is(p,"Direct")||q_is(p,"Reject")||
        q_is(p,"Pass")||q_is(p,"Compatible")||q_is(p,"PassRule")||q_is(p,"RejectDrop")||q_is(p,"Dns");
}
static int q_priority(const QRow *row){return (row->kind==Q_OTHER?0:row->kind==Q_UNKNOWN?2:4)+!row->count;}
static int q_cmp(const void *ap,const void *bp){
    const QRow *a=ap,*b=bp; int d=q_priority(a)-q_priority(b);
    if(d)return d;
    if(b->count!=a->count)return b->count-a->count;
    return wcscmp(a->name,b->name);
}
static int q_record(QReport *q,const char *name,const char *via,int uncertain,int active){
    wchar_t wide[1026],label[14]={0},group[200];
    int kind=q_decode(name,wide,QLEN(wide))&&!uncertain?q_tag(wide,label):Q_UNKNOWN;
    if(kind>q->state)q->state=kind;
    if(active==0)q->selected++;
    if(wcslen(wide)>=QNAME){wide[QNAME-2]=0x2026;wide[QNAME-1]=0;}
    int i;
    for(i=0;i<q->n;i++)if(q->rows[i].kind==kind&&!wcscmp(q->rows[i].name,wide))break;
    if(i==q->n){
        if(i==QROWS){
            ++q->extra; i=-1;
            for(int j=0;j<QROWS;j++)if(q->rows[j].kind<kind){i=j;break;}
            if(i<0)return kind;
        }else ++q->n;
        QRow *v=&q->rows[i];ZeroMemory(v,sizeof *v);
        lstrcpynW(v->name,wide,QNAME);v->kind=kind;
        lstrcpynW(v->rate,*label?label:L"待确认",QLEN(v->rate));
    }
    QRow *v=&q->rows[i];
    if(via&&*via&&q_decode(via,group,QLEN(group))){
        if(!*v->via||(!v->count&&active))lstrcpynW(v->via,group,QLEN(v->via));
        else if(wcscmp(group,v->via)&&!wcsstr(v->via,L" 等")&&wcslen(v->via)+3<QLEN(v->via))lstrcatW(v->via,L" 等");
    }
    if(active)v->count++;else v->selected++;
    return kind;
}
static void q_selected(QReport *q,cJSON *map,const char *root){
    const char *name=root;
    cJSON *seen[80];int n=0;
    while(name&&*name&&n<QLEN(seen)){
        cJSON *p=q_get(map,name);
        if(q_free(name,p))return;
        if(!p||!*q_str(p,"type"))break;
        if(!q_group(p)){q_record(q,name,root,0,0);return;}
        if(q_is(p,"LoadBalance")||q_is(p,"Relay"))break;
        for(int j=0;j<n;j++)if(seen[j]==p)goto unknown;
        seen[n++]=p;name=q_str(p,"now");
    }
unknown:
    q_record(q,root,root,1,0);
}
static int q_scan(QReport *q,const cJSON *cfg,const cJSON *proxies,const cJSON *connections){
    const char *mode=q_str(cfg,"mode");
    cJSON *map=q_get(proxies,"proxies"),*links=q_get(connections,"connections"),*p,*c;
    int rule=!_stricmp(mode,"rule"),global=!_stricmp(mode,"global"),direct=!_stricmp(mode,"direct");
    if((!rule&&!global&&!direct)||!cJSON_IsObject(map)||!map->child||(!cJSON_IsArray(links)&&!cJSON_IsNull(links))){
        q_off(q,L"控制器返回的数据不完整，稍后会自动重试。");return 0;
    }
    ZeroMemory(q,sizeof *q);q->state=Q_IDLE;
    lstrcpyW(q->mode,rule?L"规则":global?L"全局":L"直连");
    cJSON_ArrayForEach(p,map){
        if(!p->string||!*p->string||!cJSON_IsObject(p)||!*q_str(p,"type")){
            q_off(q,L"节点数据不完整，暂时无法确认。");return 0;
        }
        if(q_group(p)||q_free(p->string,p))continue;
        wchar_t name[1026];q->all++;
        if(q_decode(p->string,name,QLEN(name))&&q_tag(name,NULL)==Q_GREEN)q->low++;
    }
    cJSON_ArrayForEach(c,links){
        cJSON *chain=q_get(c,"chains"),*it;
        int bypass=0,node=0,bad=0;
        const char *group="";
        if(cJSON_IsArray(chain)){
            cJSON_ArrayForEach(it,chain){
                if(cJSON_IsString(it)&&it->valuestring&&q_group(q_get(map,it->valuestring)))group=it->valuestring;
            }
            cJSON_ArrayForEach(it,chain){
                const char *s=cJSON_IsString(it)?it->valuestring:NULL;
                if(!s||!*s){bad=1;continue;}
                cJSON *entry=q_get(map,s);
                if(q_free(s,entry)){bypass=1;continue;}
                if(q_group(entry))continue;
                int seen=0;
                for(cJSON *k=chain->child;k&&k!=it;k=k->next)if(cJSON_IsString(k)&&!strcmp(k->valuestring,s)){seen=1;break;}
                if(seen)continue;
                node++;
                if(q_record(q,s,group,0,1)!=Q_GREEN)bad=1;
            }
        }
        if(!node&&bypass&&!bad)continue;
        if(!node||bad==1){
            if(!node){q_record(q,"未解析的代理链","",1,1);bad=1;}
            else if(q->state<Q_UNKNOWN)q_record(q,"链路信息不完整","",1,1);
        }
        q->active++;if(bad)q->risk++;
    }
    if(global)q_selected(q,map,"GLOBAL");
    if(rule)cJSON_ArrayForEach(p,map){
        if(strcmp(p->string,"GLOBAL")&&q_is(p,"Selector"))q_selected(q,map,p->string);
    }
    qsort(q->rows,q->n,sizeof q->rows[0],q_cmp);
    const wchar_t *title=
        q->state==Q_OTHER?(q->rows[0].count?L"发现非 0.3x 连接":L"有分组选中其他倍率"):
        q->state==Q_UNKNOWN?L"有节点的倍率待确认":
        q->state==Q_GREEN?(q->active?L"当前代理均为 0.3x":L"当前选择均为 0.3x"):
        direct?L"当前为直连模式":L"暂无代理连接";
    lstrcpynW(q->title,title,QLEN(q->title));return 1;
}

/* 仅在本地读取 Clash Verge 的配置，不写入配置、访问记录或密钥。 */
static char *q_trim(char *p){
    while(*p==' '||*p=='\t')p++;
    size_t n=strlen(p);
    while(n&&(p[n-1]==' '||p[n-1]=='\t'||p[n-1]=='\r'))p[--n]=0;
    if(n>=2&&((p[0]=='"'&&p[n-1]=='"')||(p[0]=='\''&&p[n-1]=='\''))){p[n-1]=0;p++;}
    return p;
}
static int q_config(char *text,QConfig *cfg){
    ZeroMemory(cfg,sizeof *cfg);
    if(!strncmp(text,"\xef\xbb\xbf",3))text+=3;
    for(int i=0;text&&*text&&i<350;i++){
        char *line=text,*nl=strchr(text,'\n');
        if(!nl)break;
        *nl=0;text=nl+1;
        if(!strncmp(line,"proxies:",8))break;
        if(!strncmp(line,"external-controller:",20)){
            char *addr=q_trim(line+20),*num=strrchr(addr,':');
            if(!num)return 0;
            *num++=0;
            if(*addr&&strcmp(addr,"127.0.0.1")&&strcmp(addr,"0.0.0.0")&&_stricmp(addr,"localhost"))return 0;
            if(!*num||strlen(num)>5||num[strspn(num,"0123456789")])return 0;
            int port=atoi(num);if(port<1||port>65535)return 0;
            cfg->port=(INTERNET_PORT)port;
        }else if(!strncmp(line,"secret:",7)){
            char *token=q_trim(line+7);
            if(!*token||!strcmp(token,"null")||!strcmp(token,"~"))continue;
            if(strlen(token)>2048)return 0;
            for(char *z=token;*z;z++)if((unsigned char)*z<32||*z==127)return 0;
            if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,token,-1,cfg->key,QLEN(cfg->key)))return 0;
        }
    }
    return cfg->port!=0;
}
static int q_discover(QConfig *cfg){
    wchar_t home[MAX_PATH],path[2*MAX_PATH];
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_APPDATA,NULL,SHGFP_TYPE_CURRENT,home))||home[1]!=L':')return 0;
    HANDLE f=INVALID_HANDLE_VALUE;
    for(int i=0;i<2;i++){
        _snwprintf(path,QLEN(path),L"%ls\\io.github.clash-verge-rev.clash-verge-rev\\%ls",home,i?L"clash-verge.yaml":L"config.yaml");
        DWORD attrs=GetFileAttributesW(path);
        if(attrs==INVALID_FILE_ATTRIBUTES||attrs&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))continue;
        f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
        if(f!=INVALID_HANDLE_VALUE)break;
    }
    if(f==INVALID_HANDLE_VALUE)return 0;
    DWORD size=0;char *text=(char*)calloc(65538,1);
    int ok=text&&ReadFile(f,text,65536,&size,NULL)&&size;
    CloseHandle(f);
    if(ok){if(size<65536)text[size]='\n';ok=q_config(text,cfg);}
    if(text){SecureZeroMemory(text,65538);free(text);}
    return ok;
}
static cJSON *q_request(HINTERNET con,const wchar_t *route,const wchar_t *key,int *err){
    HINTERNET req=WinHttpOpenRequest(con,L"GET",route,NULL,NULL,NULL,WINHTTP_FLAG_REFRESH);
    if(!req)return NULL;
    cJSON *obj=NULL;char *body=NULL;
    wchar_t auth[2120]={0};
    DWORD cap=0,used=0,status=0,sz=sizeof status;
    DWORD off=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_AUTHENTICATION|WINHTTP_DISABLE_COOKIES;
    ULONGLONG since=GetTickCount64();
    if(!WinHttpSetOption(req,WINHTTP_OPTION_DISABLE_FEATURE,&off,sizeof off))goto done;
    if(*key)_snwprintf(auth,QLEN(auth),L"Authorization: Bearer %ls\r\n",key);
    if(!WinHttpSendRequest(req,*auth?auth:NULL,*auth?(DWORD)-1:0,NULL,0,0,0)||!WinHttpReceiveResponse(req,NULL))goto done;
    if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&sz,WINHTTP_NO_HEADER_INDEX))goto done;
    if(status!=200){if(status==401||status==403)*err=2;goto done;}
    for(;;){
        if(GetTickCount64()-since>5200||used>=QMAX_BODY)goto done;
        if(cap-used<8192){
            DWORD next=cap?cap*2:32768;if(next>QMAX_BODY)next=QMAX_BODY;
            char *more=(char*)realloc(body,next+1);
            if(!more)goto done;
            body=more;cap=next;
        }
        DWORD n=0;
        if(!WinHttpReadData(req,body+used,cap-used,&n))goto done;
        if(!n)break;
        used+=n;
    }
    *err=3;
    if(!used||memchr(body,0,used))goto done;
    body[used]=0;
    if(strstr(body,"\\u0000")||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,body,(int)used,NULL,0))goto done;
    obj=cJSON_ParseWithLengthOpts(body,used+1,NULL,1);
    if(obj)*err=1;
done:
    if(body){SecureZeroMemory(body,used);free(body);}
    SecureZeroMemory(auth,sizeof auth);
    WinHttpCloseHandle(req);return obj;
}
static void q_inspect(QReport *r){
    QConfig cfg={0};HINTERNET s=NULL,c=NULL;
    cJSON *mode=NULL,*nodes=NULL,*links=NULL;int err=1;
    if(!q_discover(&cfg)){q_off(r,L"找不到本机控制器，请检查 Clash Verge 设置。");goto done;}
    if(!load_net()){q_off(r,L"未能载入 Windows 网络组件。");goto done;}
    s=WinHttpOpen(L"QingBar/1.0",WINHTTP_ACCESS_TYPE_NO_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
    if(s&&WinHttpSetTimeouts(s,1400,1900,1900,2500))c=WinHttpConnect(s,L"127.0.0.1",cfg.port,0);
    if(c)mode=q_request(c,L"/configs",cfg.key,&err);
    if(mode)nodes=q_request(c,L"/proxies",cfg.key,&err);
    if(nodes)links=q_request(c,L"/connections",cfg.key,&err);
    if(mode&&nodes&&links)q_scan(r,mode,nodes,links);
    else q_off(r,err==2?L"控制器拒绝访问，请检查本机控制器。":err==3?L"控制器返回的数据不完整，稍后将重试。":L"未连接到 Clash Verge，将自动重试。");
done:
    cJSON_Delete(links);cJSON_Delete(nodes);cJSON_Delete(mode);
    if(c)WinHttpCloseHandle(c);
    if(s)WinHttpCloseHandle(s);
    SecureZeroMemory(&cfg,sizeof cfg);GetLocalTime(&r->at);
}
