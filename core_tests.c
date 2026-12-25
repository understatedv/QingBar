/* 轻栏 / 审核样例，可在离线环境运行 */
#define WinMain QingBarWinMain
#include "qingbar.c"
#undef WinMain
#include "ratio.h"
#define TEST(x) do {if(!(x)){printf("FAILED line %d: %s\n",__LINE__,#x);failures++;}++tests;}while(0)
static int failures,tests;
#define MAP "{\"proxies\":{\"GLOBAL\":{\"type\":\"Selector\",\"now\":\"GroupA\"},\"GroupA\":{\"type\":\"Selector\",\"now\":\"auto\"},\"auto\":{\"type\":\"Fallback\",\"now\":\"HK [0.3X]\"},\"HK [0.3X]\":{\"type\":\"Vmess\"},\"Danger [1X]\":{\"type\":\"Vmess\"},\"unknown\":{\"type\":\"Vmess\"},\"DIRECT\":{\"type\":\"Direct\"}}}"
static void test_case(const char *mode,const char *map,const char *links,int expected,int total,int risk){
    QReport r={0};
    cJSON *cf=cJSON_CreateObject(),*pr=cJSON_Parse(map),*con=cJSON_Parse(links);
    cJSON_AddStringToObject(cf,"mode",mode);q_scan(&r,cf,pr,con);
    TEST(r.state==expected);TEST(r.active==total);TEST(r.risk==risk);
    cJSON_Delete(cf);cJSON_Delete(pr);cJSON_Delete(con);
}
int main(int argc,char **argv){
    if(argc>1&&!strcmp(argv[1],"--live")){
        QReport r={0};q_inspect(&r);
        printf("live state=%d nodes=%d low=%d active=%d risk=%d selections=%d rows=%d\n",r.state,r.all,r.low,r.active,r.risk,r.selected,r.n);
        if(!r.state){char msg[300]={0};WideCharToMultiByte(CP_UTF8,0,r.reason,-1,msg,sizeof msg,NULL,NULL);puts(msg);}
        return r.state==Q_OFF;
    }
    /* Only one compact mark can mean "confirmed". No state adds a label. */
    const int states[]={Q_GREEN,Q_OTHER,Q_UNKNOWN,Q_IDLE,Q_OFF,Q_WAIT,-1,99};
    for (unsigned int i=0; i<sizeof states/sizeof *states; ++i){
        int n=0; SEG items[3]={0}; q_report.state=states[i];
        q_append(items,&n);
        TEST(n==1 && items[0].glyph && items[0].sh==G_RATIO && !items[0].t[0]);
        TEST(q_symbol(q_report.state)==(states[i]==Q_GREEN?Q_GREEN:Q_UNKNOWN));
    }
    TEST(Q_PERIOD==60000u);
    wchar_t rate[14];
    TEST(q_tag(L"香港03 [0.3X]",rate)==Q_GREEN);
    TEST(!wcscmp(rate,L"0.3x"));
    TEST(q_tag(L"【 0.300 倍 】",rate)==Q_GREEN);
    TEST(q_tag(L"JP [0.3×]",rate)==Q_GREEN);
    TEST(q_tag(L"JP [0.3x] [1X]",rate)==Q_UNKNOWN);
    TEST(q_tag(L"1x [0.3x]",rate)==Q_UNKNOWN);
    TEST(q_tag(L"0.3x",rate)==Q_UNKNOWN);
    TEST(q_tag(L"JP [0.31X]",rate)==Q_OTHER);
    TEST(q_tag(L"倍率：1.0",rate)==Q_OTHER);
    TEST(q_tag(L"香港 01",rate)==Q_UNKNOWN);
    TEST(q_tag(L"香港 x1",rate)==Q_OTHER);
    TEST(q_tag(L"香港 [1X]",rate)==Q_OTHER);
    TEST(!wcscmp(rate,L"1x"));
    TEST(q_tag(L"0.03X",rate)==Q_OTHER);
    TEST(q_tag(L"[0.3x] 2倍",rate)==Q_UNKNOWN);
    TEST(q_tag(L"[0.3x] [0.3]",rate)==Q_GREEN);
    char cfg1[]="external-controller: '127.0.0.1:19999'\r\nsecret: demo\nproxies:\n";
    char cfg2[]="external-controller: example.com:9090\n";
    char cfg3[]="external-controller: 127.0.0.1:90000\n";
    char cfg4[]="external-controller: 127.0.0.1:9090\nsecret: s\rInvalid\r\n";
    QConfig cfg;
    TEST(q_config(cfg1,&cfg)&&cfg.port==19999&&!wcscmp(cfg.key,L"demo"));
    TEST(!q_config(cfg2,&cfg));TEST(!q_config(cfg3,&cfg)); TEST(!q_config(cfg4,&cfg));
    test_case("rule",MAP,"{\"connections\":[{\"chains\":[\"HK [0.3X]\",\"GroupA\"]},{\"chains\":[\"DIRECT\"]}]}",Q_GREEN,1,0);
    test_case("rule",MAP,"{\"connections\":[{\"chains\":[\"Old [1x]\",\"GroupA\"]}]}",Q_OTHER,1,1);
    test_case("rule",MAP,"{\"connections\":[{\"chains\":[\"unknown\",\"auto\"]}]}",Q_UNKNOWN,1,1);
    test_case("rule",MAP,"{\"connections\":[{\"chains\":[\"HK [0.3X]\",\"Danger [1X]\"]}]}",Q_OTHER,1,1);
    test_case("rule",MAP,"{\"connections\":[{\"chains\":[]}]}",Q_UNKNOWN,1,1);
    test_case("rule",MAP,"{\"connections\":[{\"chains\":[\"GroupA\"]}]}",Q_UNKNOWN,1,1);
    test_case("global",MAP,"{\"connections\":null}",Q_GREEN,0,0);
    test_case("direct",MAP,"{\"connections\":[{\"chains\":[\"REJECT\"]}]}",Q_IDLE,0,0);
    test_case("direct",MAP,"{\"connections\":[{\"chains\":[\"old [1X]\"]}]}",Q_OTHER,1,1);
    test_case("direct",MAP,"{}",Q_OFF,0,0);
    test_case("bad",MAP,"{\"connections\":[]}",Q_OFF,0,0);
    test_case("rule","{\"proxies\":{\"M\":{\"type\":\"Selector\",\"now\":\"M\"}}}","{\"connections\":[]}",Q_UNKNOWN,0,0);
    test_case("rule","{\"proxies\":{\"M\":{\"type\":\"Selector\",\"now\":\"bad [1x]\"},\"bad [1x]\":{\"type\":\"Ss\"}}}","{\"connections\":[]}",Q_OTHER,0,0);
    test_case("rule","{\"proxies\":{\"M\":{\"type\":\"Selector\",\"now\":\"load\"},\"load\":{\"type\":\"LoadBalance\"}}}","{\"connections\":[]}",Q_UNKNOWN,0,0);
    printf("%d checks, %d failures\n",tests,failures);
    return !!failures;
}
