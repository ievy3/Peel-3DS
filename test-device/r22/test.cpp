// SPDX-License-Identifier: GPL-3.0-or-later
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <nihstro/inline_assembly.h>
#include "video_core/pica/shader_setup.h"
#include "video_core/shader/generator/glsl_fs_shader_gen.h"
#include "video_core/shader/generator/glsl_shader_gen.h"
#include "video_core/shader/generator/shader_gen.h"
#include "video_core/rasterizer_cache/peel_bottom.h"
#include "video_core/rasterizer_cache/surface_params.h"
#include "core/file_sys/peel_mods.h"
#include "core/file_sys/ncch_container.h"
#include "core/loader/loader.h"
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"failed line %d: %s\n",__LINE__,#x); exit(1);} } while(false)

void mods() {
    using namespace FileSys::PeelMods;
    CHECK(FileSys::GetModId(0x0004000E12345678ULL)==0x0004000012345678ULL);
    const std::string root="game/";
    fs::create_directories(root+"peel/A/romfs");
    fs::create_directories(root+"peel/B/exefs");
    std::ofstream(root+"peel/B/exefs/code.ips")<<"PATCH";
    fs::create_directories(root+"peel/Conflict");
    std::ofstream(root+"peel/Conflict/code.ips")<<"PATCH";
    std::ofstream(root+"peel/Conflict/code.bps")<<"BPS1";
    char name[100]{};
    CHECK(Cycle(root,0,name,100)==2 && std::string(name)==".off");
    CHECK(!fs::exists(root+"peel/.active"));
    CHECK(Resolve(root).root.empty() && !Resolve(root).legacy);
    CHECK(Cycle(root,1,name,100)==2 && Resolve(root).root=="game/peel/A/");
    CHECK(!Save(root,"../escape") && !Save(root,"Conflict"));
    CHECK(Cycle(root,1,name,100)==2 && Resolve(root).root=="game/peel/B/");
    CHECK(!Resolve("game2/").legacy && Resolve("game2/").root.empty());
    fs::remove(root+"peel/B/exefs/code.ips");
    CHECK(Resolve(root).root.empty());
    CHECK(Save(root,".default") && Resolve(root).legacy);
    FileUtil::SetUserPath(fs::current_path().string()+"/");
    FileSys::NCCHContainer cart;
    cart.ncch_header.program_id=0x0004000E12345678ULL;
    const auto path=Root(0x0004000012345678ULL);
    fs::create_directories(path+"peel/Test");
    const char ips[]={'P','A','T','C','H',0,0,1,0,1,42,'E','O','F'};
    std::ofstream(path+"peel/Test/code.ips",std::ios::binary).write(ips,sizeof ips);
    CHECK(Save(path,"Test"));
    std::vector<u8> bytes(8,0);
    CHECK(cart.ApplyCodePatch(bytes)==Loader::ResultStatus::Success && bytes[1]==42);
    std::ofstream(path+"peel/Test/code.ips",std::ios::binary)<<"PATCH";
    CHECK(cart.ApplyCodePatch(bytes)==Loader::ResultStatus::ErrorPatches);
    cart.ncch_header.program_id=0x0004000012345600ULL;
    const auto other=Root(cart.ncch_header.program_id);
    fs::create_directories(other);
    std::ofstream(other+"code.ips",std::ios::binary).write(ips,sizeof ips);
    CHECK(!fs::exists(other+"peel/.active"));
    CHECK(cart.ApplyCodePatch(bytes)==Loader::ResultStatus::ErrorNotUsed);
    CHECK(Save(other,".default") && Resolve(other).legacy);
    CHECK(Save(other,".off") && Resolve(other).root.empty());
    puts("PASS no selection skips legacy IPS, explicit Legacy and Off remain selectable");
    CHECK(cart.ApplyCodePatch(bytes)==Loader::ResultStatus::ErrorNotUsed);
    puts("PASS NCCH load, synthetic IPS, truncated patch rejection, off");
    puts("PASS per-title selection, update ID, conflict, traversal, missing mod, default");
}
void bottom() {
    struct Config {u32 address_left1,address_left2,address_right1,address_right2,width,height;};
    struct Surface {u32 addr,stride,height,pixel_format,width;bool is_tiled;};
    Config t{10,20,30,40,240,400}, b{50,60,0,0,240,320};
    Surface s{80,256,320,1,240,true}, out{60,240,320,1,240,false};
    struct Rect {int left,top,right,bottom;};
    struct Layout {
        Rect top_screen{0,0,400,240}, bottom_screen{40,240,360,480};
        bool top_screen_enabled=true, bottom_screen_enabled=true, additional_screen_enabled=false;
        float top_opacity=1, bottom_opacity=1;
    } layout;
    CHECK(PeelGL::Disjoint(layout));
    layout.bottom_screen.top=210; CHECK(!PeelGL::Disjoint(layout));
    layout.bottom_screen.top=240; layout.bottom_opacity=0.5f; CHECK(!PeelGL::Disjoint(layout));
    bool valid[3]{};
    u64 last[3]{};
    for(int i=0;i<3;++i) {
        CHECK(!PeelGL::KeepLayer(last[i], valid[i], u64{9}, true));
        CHECK(PeelGL::KeepLayer(last[i], valid[i], u64{9}, true));
        CHECK(!PeelGL::KeepLayer(last[i], valid[i], u64{10}, true));
        CHECK(!PeelGL::KeepLayer(last[i], valid[i], u64{10}, false));
        CHECK(!PeelGL::KeepLayer(last[i], valid[i], u64{10}, true));
    }
    puts("PASS three composition slots, content change, invalidation, overlap and opacity");
    CHECK(PeelGL::BottomScale() == 0.75f);
    VideoCore::SurfaceParams top{}, color{}, depth{}, output{};
    top.width=320; top.height=240;
    top.res_scale=Common::ResolutionScale::Whole(2);
    color=depth=output=top;
    for(auto* p:{&color,&depth,&output}) {
        p->half_scale_x=p->half_scale_y=true;
        PeelGL::ApplyBottomScale(*p,PeelGL::BottomScale());
        CHECK(p->GetScaledWidth()==240 && p->GetScaledHeight()==180);
        CHECK(p->reduced_scale && !p->half_scale_x && !p->half_scale_y);
        PeelGL::ApplyBottomScale(*p,1.25f);
        CHECK(!p->reduced_scale && p->GetScaledWidth()==400 && p->GetScaledHeight()==300);
    }
    CHECK(top.GetScaledWidth()==640 && top.GetScaledHeight()==480);
    puts("PASS bottom color/depth/output 320x240 -> 240x180, top scale unchanged");
    PeelGL::BottomTargets bt;
    CHECK(bt.SetScreens(t,b));
    bool change=false;
    CHECK(bt.Transfer(s,out,change) && change && bt.Matches(s));
    s.height++; CHECK(!bt.Matches(s)); s.height--;
    out.addr=20; CHECK(!bt.Transfer(s,out,change) && !bt.Matches(s));
    for(int i=0;i<5;i++)bt.Tick();
    out.addr=50; CHECK(bt.Transfer(s,out,change) && bt.Matches(s));
    for(int i=0;i<5;i++)bt.Tick();
    CHECK(!bt.Matches(s));
    b.address_left1=20; out.addr=20;
    CHECK(bt.SetScreens(t,b) && !bt.Transfer(s,out,change) && !bt.Matches(s));
    puts("PASS display target recognition, shared buffers, stale mapping, top priority");
}
int main() {
    using namespace Pica;
    using namespace Pica::Shader;
    using namespace Pica::Shader::Generator;
    using Id=nihstro::OpCode::Id;
    const auto in=nihstro::SourceRegister::MakeInput(0);
    const auto out=nihstro::DestRegister::MakeOutput(0);
    const auto bin=nihstro::InlineAsm::CompileToRawBinary({{Id::MOV,out,in},{Id::END}});
    ShaderSetup setup{};
    for(size_t i=0;i<bin.program.size();++i) setup.UpdateProgramCode(i,bin.program[i].hex);
    for(size_t i=0;i<bin.swizzle_table.size();++i) setup.UpdateSwizzleData(i,bin.swizzle_table[i].hex);
    RegsInternal regs{};
    regs.vs.output_mask.Assign(1);
    regs.rasterizer.vs_output_total.Assign(1);
    regs.rasterizer.vs_output_attributes[0].raw=0x03020100;
    regs.lighting.disable.Assign(1);
    std::set<u64> keys;
    std::set<std::string> sources;
    const auto start=std::chrono::steady_clock::now();
    for(u32 i=1;i<=256;i++){
        setup.UpdateProgramCode(24,i);
        setup.UpdateSwizzleData(12,i);
        const PicaVSConfig key(regs,setup);
        if(keys.insert(key.Hash()).second)
            sources.insert(GLSL::GenerateVertexShader(setup,key,ExtraVSConfig{}));
    }
    const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
    printf("reach=%d W=%d states=256 generated=%zu sources=%zu QEMU_us=%lld\n",PeelGL::Reachable(),PeelGL::VertexW(),keys.size(),sources.size(),(long long)us);
    CHECK(keys.size()==(PeelGL::Reachable()?1:256) && sources.size()==1 && !sources.begin()->empty());
    std::ofstream("program.vert")<<*sources.begin();
    auto hash=PicaVSConfig(regs,setup).Hash();
    setup.UpdateSwizzleData(0,bin.swizzle_table[0].hex ^ 1);
    CHECK(hash!=PicaVSConfig(regs,setup).Hash());
    setup.UpdateProgramCode(0,bin.program[1].hex);
    CHECK(setup.GetReached(0).code_hash!=setup.GetReached(1).code_hash);
    for(bool sep:{false,true}){
        const std::string stem=sep?"sep":"main";
        std::ofstream(stem+".vert")<<GLSL::GenerateTrivialVertexShader(false,sep);
        Profile profile{};
        profile.has_minus_one_to_one_range=1;
        profile.has_separable_shaders=sep;
        for(bool w:{false,true}){
            FSConfig cfg(regs);
            cfg.framebuffer.alpha_test_func.Assign(FramebufferRegs::CompareFunc::Always);
            cfg.framebuffer.depth_from_viewport.Assign(0);
            cfg.framebuffer.color_unused.Assign(1);
            cfg.framebuffer.depthmap_enable.Assign(w?RasterizerRegs::WBuffering:RasterizerRegs::ZBuffering);
            auto code=GLSL::GenerateFragmentShader(cfg,UserConfig{},profile);
            CHECK((code.find("float depth = w_depth;")!=std::string::npos)==(w && PeelGL::VertexW()));
            std::ofstream(stem+(w?"W":"Z")+".frag")<<code;
        }
    }
    bottom();
    mods();
}
