# assimp のライブラリの作り方

`lib` の中のライブラリは、assimp v5.4.3 のソースから、読み込む形式を絞り、デバッグ情報を付けずにビルドした物です。

- 読める形式：FBX、OBJ、glTF 2.0（.gltf / .glb）
- 外した物：ほかの形式の読み込み、書き出し、glTF 1.0、ツール、テスト
- リポジトリを軽くするため、デバッグ情報は付けていません。Debug 用もサイズ優先で最適化してあり、assimp の中へはステップ実行できません。

## 手順

Visual Studio 付属の CMake を使います。`<src>` は assimp のソース、`<out>` は作業用のフォルダです。

```powershell
git clone --depth 1 --branch v5.4.3 https://github.com/assimp/assimp.git <src>
```

共通の設定（下の2つのどちらにも付けます）：

```
-G "Visual Studio 18 2026" -A x64 -DBUILD_SHARED_LIBS=OFF -DASSIMP_BUILD_TESTS=OFF -DASSIMP_BUILD_ASSIMP_TOOLS=OFF -DASSIMP_INSTALL=OFF -DASSIMP_NO_EXPORT=ON -DASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT=OFF -DASSIMP_BUILD_FBX_IMPORTER=ON -DASSIMP_BUILD_OBJ_IMPORTER=ON -DASSIMP_BUILD_GLTF_IMPORTER=ON -DASSIMP_BUILD_ZLIB=ON -DASSIMP_WARNINGS_AS_ERRORS=OFF -DASSIMP_INSTALL_PDB=OFF -DASSIMP_INJECT_DEBUG_POSTFIX=OFF
```

Release と Development 用（`lib\Release`）：

```powershell
cmake -S <src> -B <out>\buildR <共通の設定> "-DCMAKE_CXX_FLAGS_RELEASE=/O1 /Ob1 /DNDEBUG /DASSIMP_BUILD_NO_GLTF1_IMPORTER" "-DCMAKE_C_FLAGS_RELEASE=/O1 /Ob1 /DNDEBUG"
cmake --build <out>\buildR --config Release --target assimp
```

Debug 用（`lib\Debug`）は、エンジンの Debug と同じデバッグ用のランタイムにそろえて、Release の構成でビルドします：

```powershell
cmake -S <src> -B <out>\buildD <共通の設定> -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL "-DCMAKE_CXX_FLAGS_RELEASE=/O1 /Ob1 /D_DEBUG /DASSIMP_BUILD_NO_GLTF1_IMPORTER" "-DCMAKE_C_FLAGS_RELEASE=/O1 /Ob1 /D_DEBUG"
cmake --build <out>\buildD --config Release --target assimp
```

## 置く場所

| できた物 | 置く場所 |
|---|---|
| `buildR\lib\Release\assimp-vc145-mt.lib` | `lib\Release\assimp-vc145-mt.lib` |
| `buildR\contrib\zlib\Release\zlibstatic.lib` | `lib\Release\zlibstatic.lib` |
| `buildD\lib\Release\assimp-vc145-mt.lib` | `lib\Debug\assimp-vc145-mtd.lib`（名前を変える） |
| `buildD\contrib\zlib\Release\zlibstatic.lib` | `lib\Debug\zlibstaticd.lib`（名前を変える） |
| `<src>\include` と `buildR\include\assimp\*.h` | `include` |

読める形式を増やすときは、共通の設定に `-DASSIMP_BUILD_<形式>_IMPORTER=ON` を足します。
