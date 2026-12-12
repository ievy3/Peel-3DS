// SPDX-License-Identifier: GPL-3.0-or-later
// CALL encoding follows Azahar src/tests/video_core/shader.cpp.
// Copyright 2023-2026 Citra Emulator Project / Azahar Emulator Project, GPL-2.0-or-later.
// Modified for Peel on 2026-12-12 to test early END in nested calls and save errors.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <nihstro/inline_assembly.h>
#include "core/file_sys/disk_archive.h"
#include "video_core/pica/shader_unit.h"
#include "video_core/shader/shader_jit_a64_compiler.h"

#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAIL %d: %s\n", __LINE__, #cond); std::exit(1); } } while (false)

static void shader(bool early_end, bool logarithm) {
    using Id = nihstro::OpCode::Id;
    const auto input = nihstro::SourceRegister::MakeInput(0);
    const auto output = nihstro::DestRegister::MakeOutput(0);
    const auto bin = nihstro::InlineAsm::CompileToRawBinary({
        {Id::NOP}, {Id::END}, {Id::NOP}, {Id::END},
        {logarithm ? Id::LG2 : Id::EX2, output, input}, {Id::END},
    });
    Pica::ProgramCode code{};
    Pica::SwizzleData swizzle{};
    for (size_t i = 0; i < bin.program.size(); ++i) code[i] = bin.program[i].hex;
    for (size_t i = 0; i < bin.swizzle_table.size(); ++i) swizzle[i] = bin.swizzle_table[i].hex;
    nihstro::Instruction call{};
    call.opcode = nihstro::OpCode(Id::CALL);
    call.flow_control.dest_offset = 2;
    call.flow_control.num_instructions = 1;
    code[0] = call.hex;
    call.flow_control.dest_offset = 4;
    call.flow_control.num_instructions = early_end ? 2 : 1;
    code[2] = call.hex;
    Pica::ShaderSetup setup;
    setup.UpdateProgramCode(code);
    setup.UpdateSwizzleData(swizzle);
    Pica::Shader::JitShader jit;
    jit.Compile(&code, &swizzle);
    for (int n = 0; n < 64; ++n) {
        Pica::ShaderUnit unit;
        const float value = 1 << (n % 3);
        unit.input[0].x = Pica::f24::FromFloat32(value);
        jit.Run(setup, unit, 0);
        const float out = unit.output[unit.output_bank][0].x.ToFloat32();
        CHECK(std::abs(out - (logarithm ? std::log2(value) : std::exp2(value))) < 0.001f);
    }
}

static void storage() {
    char dir[] = "/tmp/peel-save-XXXXXX";
    CHECK(mkdtemp(dir));
    const std::string path = std::string(dir) + "/save";
    const std::string tmp = path + ".tmp";
    const u8 data[] = {7, 8, 9};
    FileSys::Mode mode{.hex = 3}; // read and write
    {
        FileUtil::IOFile f(tmp, "wb");
        CHECK(f.WriteBytes(data, sizeof(data)) == sizeof(data));
        CHECK(f.Sync() && f.Close());
        CHECK(FileUtil::CreateEmptyFile(path));
        CHECK(FileUtil::Rename(tmp, path));
        CHECK(FileUtil::SyncDirectory(dir));
    }
    {
        FileSys::DiskFile file(FileUtil::IOFile(path, "rb+"), mode, nullptr);
        u8 buf[8]{};
        const auto got = file.Read(0, sizeof(buf), buf);
        CHECK(!got.Failed() && *got == sizeof(data) && buf[2] == 9);
        CHECK(!file.Write(3, sizeof(data), true, false, data).Failed());
        CHECK(file.GetSize() == 6);
        CHECK(file.SetSize(2) && file.GetSize() == 2);
    }
    {
        FileSys::DiskFile ro(FileUtil::IOFile(path, "rb"), mode, nullptr);
        CHECK(!ro.SetSize(9));
        CHECK(ro.GetSize() == 2);
    }
    {
        FileUtil::IOFile full("/dev/full", "wb");
        CHECK(full.IsOpen());
        FileSys::DiskFile disk(std::move(full), mode, nullptr);
        CHECK(disk.Write(0, sizeof(data), true, false, data).Failed());
    }
    CHECK(std::filesystem::remove(path));
    CHECK(std::filesystem::remove(dir));
}

int main() {
    for (bool early : {false, true})
        for (bool log : {false, true}) shader(early, log);
    std::puts("PASS 256 ARM64 PICA runs including nested CALL, RET, early END, EX2 and LG2");
    storage();
    std::puts("PASS save sync, rename, EOF, resize, read-only and full device");
}
