# ModSDK distribution evidence and source access

Status: **candidate only; distribution hold remains active**. This document is a technical record, not a completed legal determination.

## Build inputs

- The project's own corresponding source is in PROJECT-SOURCE.tar.gz in the candidate package, identified by BUILD.txt. It contains the build workflow and CMake configuration.
- The build uses the publisher's [ModSDK 1.6.0-beta.1 SDK archive](https://git.gtahub.st/jack/mod-sdk/releases/download/v1.6.0-beta.1/modsdk-1.6.0-sdk.zip), SHA-256 `092d563f89aca1d01b6f97cc59331467a46e577962ac125edb9b5777c2748d4a`. The publisher's [source repository](https://git.gtahub.st/jack/mod-sdk) and [release](https://git.gtahub.st/jack/mod-sdk/releases/tag/v1.6.0-beta.1) are reference locations; the release tag resolves to [commit b997e06821f660d91ff084d827a245d3ff8ff99f](https://git.gtahub.st/jack/mod-sdk/src/commit/b997e06821f660d91ff084d827a245d3ff8ff99f). Durable access and exact source correspondence still require verification.
- Configure a Windows x64 target with the SDK's CMake package and the exact include directory using the instructions in .github/workflows/modsdk.yml. The designer is not required.
- The host supplies imgui.dll. Do not copy the host, game binaries, saves or unrelated SDK files into the mod distribution.

## Reviewed notices

CI run 49013680740, commit 1be095d02daedef41b95019e09f04c365076f372, produced audit artifact 16633472368. Independent inspection verified ZIP integrity and SHA-256 `327f3e5b041be51346e281fd0ea609955d09170dfaaa715618572168c17d710c` and all four retained notice file hashes against the 129-file inventory. The actual archive texts identify ModSDK, ImGui and rage.tools as MIT. THIRD_PARTY.md also identifies MinHook as BSD-2-Clause and certain NativeDB parameter data as CC BY 4.0. It identifies ImGui v1.93.1 at 1ddd7ee13d12cf2663ca175141e38398fab39711 and MinHook v1.3.4 at c3fcafdc10146beb5919319d0683e44e3c30d537. These are publisher-recorded identities, not independent source correspondence proof.

The PE audit lists imgui.dll and KERNEL32.dll as direct imports, including 13 named ImGui imports. It does not by itself establish which inline or static code is embedded. The candidate includes copies of the exact SDK notices in licenses/modsdk, rather than replacing those notices with the project GPL. No SDK library or game binary is intentionally bundled.

## Still required before public binary distribution

- Inspect exact SDK build inputs, including compiled headers, CMake package scripts and the import library, to establish what is incorporated and what is external.
- Verify the corresponding SDK and ImGui source revisions, any generated inputs needed to rebuild, and the applicable terms and attribution for incorporated data.
- Provide a durable complete corresponding-source path for the distributed version, verify a clean rebuild and include all required notices.
- Review relevant dependency security issues and record any mitigation.
- Preserve the previously distributed MIT release and keep the new GPL binary upload hold until review is complete.

The development package and its source/access information are not a final GPL distribution offer.

## Exact revision correspondence check

The publisher release identifies commit b997e06821f660d91ff084d827a245d3ff8ff99f and describes imgui.lib as an import library. Commit f06655fd1f4a648238225abfb51b1397621735c3 adds a CI check that fetches the exact Git revision and compares the SHA-256 of the ABI header, two CMake scripts and the license against the files in the pinned SDK ZIP. The audit preserves the resulting hashes even when the comparison fails. A successful result establishes correspondence for those four files only. Generated SDK metadata, ImGui headers and actual compiler/link inputs still require review. Do not lift the binary distribution hold on the strength of this check alone.

## Verified actual inputs (run 49015423031)

[Audit run](https://github.com/larbob1/Lards-Speedometer/actions/runs/49015423031), project commit b0d50ed4d1584399c2372c04156ba979f74d5661, artifact 16634800907. Independently checked ZIP CRCs and SHA-256 59dbb1a9dd713201fa841a9be5580d746414ad2f2aacde7c183f897f7b729e4d. MSBuild tracked the following exact SDK inputs:

| Input | SHA-256 |
| --- | --- |
| include/imgui/imconfig.h | d9eebb853e534e39692f96c7521146f77017c9096c6945a5635a0737abefe48e |
| include/imgui/imgui.h | c4dcee70b1b8cc8eac755a6fad7d537a84ef06e739c1f68a7a92030bd2e0be18 |
| include/modsdk/modsdk.h | ca73f33404e291937c2efbfc2f6052233e23d9492ddad10d034846262bd47688 |
| lib/imgui.lib | 1626700b31e0a80140906052e2bd96c1bb1091ed31f67fe28f781397831abfe5 |

All three compiled headers match exact upstream revisions byte for byte. The two ModSDK CMake scripts and both upstream license texts also match. The import library remains pinned by digest, not independently regenerated; inspect its member types and import records next. No claim is made that compiler read logs cover every build-time configuration input or that the audit is a complete security review. The CI now requires this four-input inventory, exact source correspondence and matching SDK inventory hashes; changes require explicit review. No binary distribution authorized yet.

## Import library structural review

[SDK build 49016062006](https://github.com/larbob1/Lards-Speedometer/actions/runs/49016062006), commit 316c22b108b014e2c2c4e76aee671ffef32a8d76, artifact 16633824170. Downloaded ZIP SHA-256 725ac52baa84f38c2ae87f6b15dad186159f664191dd44690d0f09c81e8b7756 and all ZIP CRCs independently verified. The pinned import library contains 1,286 x64 short import records, all naming imgui.dll, and three ordinary COFF objects. Their sections are .debug$S and .idata$2/$3/$4/$5/$6 only, with zero sections marked code or executable. The three ordinary members have the following digests:

- 01468b5b5b94163e0ee9099b58436013de10e2590abcff37c06f424fedd09dcb
- 18d1d3c0d9cb5e3722a8fe4be53da7df367b503ef29c781b9a6d6bd3f64a9bae
- a33fdadc57030c47eaa7e954e566c5d86a61034d84267e065a638d29805f1859

This supports classification as an import library rather than a static ImGui implementation library. The build does not ship imgui.dll, the loader, or the SDK ZIP. CI now checks the reviewed structural baseline and the three descriptor hashes. The audit does not establish legal compliance on its own: complete source/build-input availability, applicable license terms, dependency security and the final reviewed package remain open.

## Packaged project source rebuild (verified)

Run [49016672227](https://github.com/larbob1/Lards-Speedometer/actions/runs/49016672227) at 12ecdb3d239cdc13a0c627d7047f4b00800f47ce passed a clean rebuild from the exact source tarball extracted from the candidate package. Audit artifact 16633844715 was independently checked: SHA-256 81d7addeed98e200d30e0b11a977ad51c932d3f0b790fe10028efb298988d1d8; all ZIP CRCs passed. The source archive digest was fae3a1b5ec2b375077ceb433826a8e7ae667170b81d054f0505afa60740d0600. Both original and rebuilt DLLs passed the x64/entry-point checks and import imgui.dll and kernel32.dll only. The rebuilt adapter tests passed. The two binary digests differed; this is rebuildability evidence, not a reproducible-build claim. The external SDK was the same verified archive in both builds.

## Dependency security screening (2026-12-12)

- [ImGui security policy](https://github.com/ocornut/imgui/security) lists no published repository advisories at inspection. Its intended trust model assumes trusted code/data. The pinned v1.93.1 is identified in the [upstream releases](https://github.com/ocornut/imgui/releases). This project uses the host ImGui runtime; it does not distribute that runtime or independently certify the host.
- The [ModSDK release](https://git.gtahub.st/jack/mod-sdk/releases/tag/v1.6.0-beta.1) is a beta, with publisher testing on LarpCity 1.2.4 and game build 1794606036. No dedicated public SDK security advisory listing was located during this limited search. This is not proof of absence of vulnerabilities or compatibility with later loaders.
- Preserve exact dependency pins, bounded custom theme parsing, no bundled external runtime, and fail-closed host/API checks. Actual host behavior and security cannot be inferred from synthetic tests. A later security review should revisit these sources and applicable vulnerability databases at candidate promotion.

The project source archive rebuild passed; durable access to external build inputs and the final distribution review remain open. Do not lift the binary hold based only on this screening.

## Standalone build recipe

The source archive includes tools/rebuild_mod.ps1. On a Windows build machine with PowerShell 7, CMake and Visual Studio C++ x64 build tools, obtain the pinned SDK ZIP from the publisher link above and extract the project source archive into a separate workspace. From that extracted source directory, run:

```powershell
pwsh -File tools/rebuild_mod.ps1 -SdkArchive C:\Downloads\modsdk-1.6.0-sdk.zip -WorkDirectory C:\Builds\speedo-clean
```

Use a new nonexistent work directory outside the game installation. The script checks the original archive and its workspace copy against the pinned SHA-256, extracts only into the new directory, configures the Windows x64 mod without Qt, builds the DLL and runs the synthetic adapter tests. It does not install the mod or modify game files. The CI packaged-source rebuild invokes this same recipe from the extracted tarball. This recipe still depends on access to the pinned SDK ZIP; it does not establish a complete durable source offer or validate actual gameplay.

## Minimal dependency bundle evaluation

The standalone rebuild recipe passed in [run 49017292683](https://github.com/larbob1/Lards-Speedometer/actions/runs/49017292683), commit 33071c0bbd3ae7f0fac71b56c0a11bfca2f711e9. Independently verified artifact 16635411189 (SHA-256 c9d5e0f88e33820d7e20205b811b213cd471fd4308bec9d208087c18b68ab5eb and all CRCs). The original and independently rebuilt DLLs again had only imgui.dll and kernel32.dll direct dependencies; adapter tests passed and binary hashes differed.

The next evaluation builds against an isolated 12-file subset of the pinned SDK: the three compiled headers, ImGui import library, four CMake package files and four original notices. Every file is checked against the reviewed inventory and rechecked after archive extraction. The source archive is built with explicit paths to this subset; adapter tests remain required. This is a candidate build-input archive, not yet a corresponding-source offer or a public package. Review the generated CMake files, actual dependency trace and applicable terms before choosing durable distribution. The full SDK and loader are not bundled with the mod. CI retains metadata only.

## Verified minimal SDK reconstruction

Run [49017905058](https://github.com/larbob1/Lards-Speedometer/actions/runs/49017905058) at 2c49e700fe37c3b29eb4530d52cab2084248852b passed the 12-file isolated dependency rebuild and adapter tests. Audit artifact 16635736131 was downloaded and its CRCs and SHA-256 independently checked (31394fcced4e87778b2ed84e17d29c86449aa609a890bfa2803cad00075cca58). The exact member names, sizes and digests are now retained in tools/modsdk-build-inputs.json. The standalone script accepts the candidate subset with the -MinimalBundle switch, validates all member hashes before extraction, and checks them again after extraction; CI invokes that same path. ZIP metadata may vary, so member hashes rather than a universal ZIP digest identify this subset. The new script path requires CI verification. The subset is not publicly distributed; generated CMake source provenance, applicable terms, and durable access are still to be settled.

## Generated CMake source discovery (verified)

Run [49018589646](https://github.com/larbob1/Lards-Speedometer/actions/runs/49018589646) passed, including the standalone minimal-bundle build. Audit artifact 16634879867 has verified SHA-256 3a982cade88d5e8c00d0f9dd69e2f80bb64136b32b61202f22876f88b254a7f7 and ZIP CRCs. The exact SDK source checkout identified CMakeLists.txt (SHA-256 a1ac0ad1265a89a50a91993fe3c2c3be6966ddbebdeb0cdc49edef348d05872d), with generation markers at lines 31, 69, 70 and 72, including write_basic_package_version_file at line 70. cmake/modsdk-mod.cmake and tests/sdk_template.cmake also contain references. This is source discovery, not proof of exact generation or complete correspondence. Next review the upstream CMake generation statements and required inputs, then determine a durable source distribution route. The audit-only upload hold remains.

## Self-contained build-input staging candidate

The staged experimental mod archive now includes SDK-BUILD-INPUTS.zip alongside PROJECT-SOURCE.tar.gz. The nested ZIP consists solely of the 12 checksum-pinned build-input files, including their original notices; it does not contain a host executable, ImGui runtime DLL, full SDK, game files or saves. The outer package checksum manifest covers the nested archive. CI extracts the outer archive, compares the nested ZIP to the originally staged bundle and invokes the standalone rebuild script against the two extracted inputs. No network dependency fetch is needed by that reconstruction command, assuming the Windows compiler and CMake are installed. The CI job itself still fetches the pinned SDK to create the candidate.

To reconstruct from an approved future package, extract PROJECT-SOURCE.tar.gz and run the recipe from the extracted project tree with -MinimalBundle and -SdkArchive pointing to SDK-BUILD-INPUTS.zip. The manifest pins each member rather than relying on ZIP metadata. The original full SDK rebuild remains an independent cross-check. No new binary or dependency bundle is uploaded by this workflow. This staging change is pending verification and does not settle final legal review, upstream generated-file provenance, or host compatibility.

## Verified self-contained package reconstruction

Run [49019476902](https://github.com/larbob1/Lards-Speedometer/actions/runs/49019476902) at b379a55143c895a78b0b6e3d9d4fbc941ffc2dc9 passed the package round trip, full SDK rebuild and reconstruction using the included minimal SDK archive. Downloaded audit artifact 16636556019 and independently verified its SHA-256 e1809a0c093d68cd6ee06c3e2ac0dedb4fdd2e6e1b50e1f552a0a17805c3630b and all ZIP CRCs. Recorded identities:

- Packaged project source SHA-256: 26226d0032bb77cb5f62b9122e8ffc1f27652e00872a0caa5f12f958853e9be1.
- Packaged SDK build-input ZIP SHA-256: f4c35713510755050e3ce67694fd68caae08c5fa00153a382ddb76ccfe918a74.
- Original DLL SHA-256: 57d8d6390a24b9a5d2cc0f3a93ebfa2ed019fc42393fa8631b92785f01f52af8.
- Minimal-input rebuilt DLL SHA-256: 9910a7306034067b51df389a4e8b852a31fcf346d9ad97e16c112a8a8d0be89c.

The audit explicitly records bundle_from_extracted_mod_package=true and adapter_tests_passed=true; the separate full SDK rebuild reports the same direct imports (imgui.dll and kernel32.dll) as the original. The independent audit ZIP contains metadata only; the candidate package itself remains unavailable for independent extraction outside CI. This proves the tested technical rebuild path, not byte-identical binaries, completed legal review or a compatible actual game host. The next distribution decision is whether the reviewed source and build-input archive constitute an adequate corresponding-source offer for the proposed binary, including the generated CMake inputs and host interface. Document the determination before authorizing distribution. Do not introduce extra mandatory gates merely to repeat already successful tests.

## Distribution decision: external host boundary (2026-12-12)

The technical rebuild gate is satisfied by run 49019476902. The mod is an in-process DLL designed for the ModSDK host callback interface and host-supplied ImGui. The package contains neither the game nor the external loader. Those facts and the MIT notices on the build inputs are useful evidence but do not, by themselves, resolve the scope of GPLv3 Corresponding Source or whether a particular combination is a single covered work.

Relevant primary guidance: [GPLv3 sections 1, 6 and 7](https://www.gnu.org/licenses/gpl-3.0.html) and [FSF FAQ on GPL plug-ins in nonfree programs](https://www.gnu.org/licenses/gpl-faq.html#GPLPluginsInNF). The FSF discusses a special linking permission as a possible solution where the plug-in and a nonfree host form a combined program. This is guidance, not a binding adjudication of this particular mod; direct access to the GNU pages failed during this review, so the GPL text was cross-checked using [GNU GCC's copy of GPLv3](https://gcc.gnu.org/onlinedocs/libstdc++/manual/appendix_gpl.html).

Decision remains with the copyright holder, following qualified review of applicable rights:
1. Retain unmodified GPL-3.0-only and establish that distributing the DLL for the specified host is compliant, including any required corresponding source.
2. Consider a narrowly scoped GPLv3 section 7 additional permission for the independent game/loader interface, subject to authority from all relevant copyright holders and review of third-party terms. This is not permission to redistribute the game or host and would not change the GPL policy for the independent Qt designer.
3. Until resolved, keep source development available under the existing policy and do not publish the new GPL DLL.

No license text, SPDX identifier, prior release or contributor terms changed in this review. Do not treat technical rebuild success as legal approval. Do not assume that a linking exception would resolve unrelated third-party license or corresponding-source obligations. The previously released MIT copies retain their rights. The separate browser designer distribution review remains independent.
