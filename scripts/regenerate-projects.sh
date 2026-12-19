#!/usr/bin/env bash
# Regenerates the Xcode and Visual Studio 2022 projects from Kronos.jucer with the JUCE 8.0.15 Projucer,
# then makes the tracked Visual Studio projects independent of where JUCE lives on a Windows machine.
#   JUCE: a JUCE 8.0.15 checkout at ../juce-8.0.15 (the .jucer's module paths), with its Projucer built.
#   Windows builds find JUCE through $(KronosJuceModules), set in Builds/VisualStudio2022/KronosJuce.props.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJUCER="${PROJUCER:-${ROOT}/../juce-8.0.15/extras/Projucer/Builds/MacOSX/build/Release/Projucer.app/Contents/MacOS/Projucer}"
cd "${ROOT}"
"${PROJUCER}" --resave Kronos.jucer
/usr/bin/python3 -I - <<'PY'
import pathlib
root = pathlib.Path(".")
jucer = root / "Kronos.jucer"
jucer.write_bytes(jucer.read_bytes().replace(b"\r\n", b"\n"))   # the Projucer writes CRLF; the repo keeps LF
release_step = (
    '    <PostBuildEvent>\r\n'
    '      <Command>if /I &quot;$(ProjectName)&quot;==&quot;Kronos_StandalonePlugin&quot; powershell -NoProfile '
    '-ExecutionPolicy Bypass -File &quot;$(SolutionDir)..\\..\\scripts\\release\\windows-release.ps1&quot; '
    '-SolutionDir &quot;$(SolutionDir)..\\..&quot; -Configuration &quot;$(Configuration)&quot; '
    '-Platform &quot;$(Platform)&quot; -TriggeredByPostBuild</Command>\r\n'
    '    </PostBuildEvent>\r\n')
for f in sorted((root / "Builds/VisualStudio2022").glob("*.vcxproj*")):
    s = f.read_bytes().decode()
    s = s.replace("..\\..\\..\\juce-8.0.15\\modules", "$(KronosJuceModules)")
    if f.suffix == ".vcxproj":
        anchor = '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props"/>'
        if "KronosJuce.props" not in s:
            s = s.replace(anchor, '  <Import Project="KronosJuce.props"/>\r\n' + anchor, 1)
        if f.name == "Kronos_SharedCode.vcxproj" and "$(KRONOS_OPENSSL_ROOT)" not in s:
            s = s.replace("<AdditionalIncludeDirectories>", "<AdditionalIncludeDirectories>$(KRONOS_OPENSSL_ROOT)\\include;")
        if f.name in {"Kronos_StandalonePlugin.vcxproj", "Kronos_VST3.vcxproj"} and "$(KRONOS_OPENSSL_ROOT)" not in s:
            s = s.replace("<AdditionalDependencies>Kronos.lib;", "<AdditionalDependencies>Kronos.lib;$(KRONOS_OPENSSL_ROOT)\\lib\\libcrypto.lib;Crypt32.lib;Ws2_32.lib;Advapi32.lib;User32.lib;Bcrypt.lib;")
        if f.name == "Kronos_StandalonePlugin.vcxproj" and "windows-release.ps1" not in s:
            rel = s.index("  <ItemDefinitionGroup Condition=\"'$(Configuration)|$(Platform)'=='Release|x64'\">")
            end = s.index("  </ItemDefinitionGroup>", rel)
            s = s[:end] + release_step + s[end:]
    assert "juce-8.0.15" not in s, f
    f.write_bytes(s.encode())
print("Visual Studio projects use $(KronosJuceModules)")
PY
