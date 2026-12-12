// SPDX-License-Identifier: GPL-3.0-or-later
#define main peel_frontend_main
#include "../front/peel.c"
#undef main
#include <assert.h>
int main(void) {
    for (int i=0; i<5; ++i) unsetenv(gl_names[i]);
    gl_options_load(".");
    assert(picks[0] && picks[1] && !picks[2] && picks[3] && !picks[4]);
    for(int i=0;i<5;i++) assert(gl_adjust(i,1)==0);
    assert(picks[2]==5);
    for(int i=0;i<5;i++) unsetenv(gl_names[i]);
    picks[2]=0;
    gl_options_load(".");
    assert(picks[2]==5 && !strcmp(getenv("PEEL_BOTTOM_SCALE"),"0.75"));
    struct pm_view scale_view={0};
    gl_options_view(&scale_view,1,0);
    assert(!strcmp(scale_view.value[2],"0.75x"));
    assert(gl_adjust(2,1)==0 && picks[2]==1);
    for(int i=0;i<5;i++) unsetenv(gl_names[i]);
    memset(picks,0,sizeof picks);
    gl_options_load(".");
    assert(!picks[0] && !picks[1] && picks[2]==1 && !picks[3] && picks[4]);
    assert(!strcmp(getenv("PEEL_BOTTOM_SCALE"),"1"));
    assert(gl_adjust(2,-1)==0 && picks[2]==5);
    assert(gl_adjust(2,-1)==0 && picks[2]==0);
    assert(gl_adjust(2,-1)==0 && picks[2]==4);
    for(int id=0;id<=4;id++) {
        FILE *f=fopen(settings_file,"w");
        assert(f);
        fprintf(f,"v1 0 0 %d 1 0\n",id);
        fclose(f);
        unsetenv("PEEL_BOTTOM_SCALE");
        gl_options_load(".");
        assert(picks[2]==id);
    }
    puts("PASS 0.75x menu order, label, save/reload and existing scale IDs");
    struct pm_view v={0};
    mod_count=1;
    strcpy(mod_name,".off");
    gl_options_view(&v,0,0);
    assert(!strcmp(v.value[5],"Off"));
    strcpy(mod_name,".default");
    gl_options_view(&v,1,0);
    assert(!strcmp(v.value[5],"기존 모드"));
    strcpy(mod_name,"테스트프로필테스트프로필테스트프로필테스트프로필");
    for(int lang=0;lang<4;lang++) {
        gl_options_view(&v,lang,0);
        assert(v.options && !strcmp(v.value[2],"2x") && v.stepper[5] && !v.stepper[6]);
        assert(strlen(v.value[5])<48);
    }
    puts("PASS frontend defaults, save/reload, wrap, 4 languages and UTF-8 profile names");
}
