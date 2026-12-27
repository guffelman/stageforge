#include "platform/shader_compiler.hpp"

#include <array>
#include <format>
#include <regex>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

std::string firstError(const std::string& log) {
    static const std::regex kError(
        R"(error\[\w+\]: ([^\n]*)\n *--> [^:\n]*:(\d+):\d+(?:\n[ \d]*\|[^\n^]*)*(?:\^+ ([^\n]*))?)");
    std::smatch found;
    if (!std::regex_search(log, found, kError)) {
        return "the graphics card does not accept this shader";
    }
    return std::format("line {}: {}", found.str(2), found.str(found[3].matched ? 3 : 1));
}

Slang::ComPtr<slang::IBlob> build(slang::ISession& session, const std::string& source,
                                  SlangStage stage, slang::IBlob** log) {
    slang::IModule* module =
        session.loadModuleFromSourceString("effect", "effect.slang", source.c_str(), log);
    if (module == nullptr) {
        return {};
    }
    Slang::ComPtr<slang::IEntryPoint> entry;
    module->findAndCheckEntryPoint("main", stage, entry.writeRef(), log);
    if (!entry) {
        return {};
    }
    const std::array<slang::IComponentType*, 2> parts{module, entry.get()};
    Slang::ComPtr<slang::IComponentType> whole;
    session.createCompositeComponentType(parts.data(), parts.size(), whole.writeRef(), log);
    Slang::ComPtr<slang::IComponentType> linked;
    if (!whole || SLANG_FAILED(whole->link(linked.writeRef(), log))) {
        return {};
    }
    Slang::ComPtr<slang::IBlob> code;
    linked->getEntryPointCode(0, 0, code.writeRef(), log);
    return code;
}

}  // namespace

slang::IGlobalSession& ShaderCompiler::compiler() {
    if (!compiler_) {
        SlangGlobalSessionDesc desc{};
        desc.enableGLSL = true;
        if (SLANG_FAILED(slang::createGlobalSession(&desc, compiler_.writeRef()))) {
            stagekit::fail("the shader compiler does not start");
        }
    }
    return *compiler_;
}

CompiledShader ShaderCompiler::compile(const std::string& source, SlangStage stage) {
    slang::TargetDesc target{};
    target.format = SLANG_SPIRV;
    target.profile = compiler().findProfile("spirv_1_5");
    slang::SessionDesc desc{};
    desc.targets = &target;
    desc.targetCount = 1;
    desc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;
    Slang::ComPtr<slang::ISession> session;
    if (SLANG_FAILED(compiler().createSession(desc, session.writeRef()))) {
        stagekit::fail("the shader compiler does not start");
    }
    Slang::ComPtr<slang::IBlob> log;
    const Slang::ComPtr<slang::IBlob> code = build(*session, source, stage, log.writeRef());
    if (!code) {
        return {{}, firstError(log ? static_cast<const char*>(log->getBufferPointer()) : "")};
    }
    const auto* bytes = static_cast<const std::byte*>(code->getBufferPointer());
    return {{bytes, bytes + code->getBufferSize()}, {}};
}

}  // namespace stageforge
