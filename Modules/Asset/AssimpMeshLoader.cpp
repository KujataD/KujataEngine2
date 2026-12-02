#include "AssimpMeshLoader.h"

#include "AssetPath.h"

#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace KujataEngine {

/// <summary>
/// assimpの右手座標系で列ベクトルに掛ける行列を、このエンジンの左手座標系で行ベクトルに掛ける行列に直す。
/// </summary>
static Matrix4x4 ConvertMatrix(const aiMatrix4x4& source) {
	// 列ベクトル用を行ベクトル用にするために、転置して写す。
	Matrix4x4 matrix;
	matrix.m[0][0] = source.a1; matrix.m[0][1] = source.b1; matrix.m[0][2] = source.c1; matrix.m[0][3] = source.d1;
	matrix.m[1][0] = source.a2; matrix.m[1][1] = source.b2; matrix.m[1][2] = source.c2; matrix.m[1][3] = source.d2;
	matrix.m[2][0] = source.a3; matrix.m[2][1] = source.b3; matrix.m[2][2] = source.c3; matrix.m[2][3] = source.d3;
	matrix.m[3][0] = source.a4; matrix.m[3][1] = source.b4; matrix.m[3][2] = source.c4; matrix.m[3][3] = source.d4;

	// 頂点のXを反転して左手にするので、行列もXの反転で前後から挟む。Xが片方だけに関わる成分の符号が変わる。
	for (int i = 1; i < 4; i++) {
		matrix.m[0][i] = -matrix.m[0][i];
		matrix.m[i][0] = -matrix.m[i][0];
	}
	return matrix;
}

/// <summary>
/// ファイルの長さ1が何メートルかを返す。FBXは単位をファイルごとに持ち、ほかの形式は1メートルとして扱う。
/// </summary>
static float GetMetersPerUnit(const aiScene* scene) {
	// FBXが持つ値は、長さ1が何センチメートルかを表す。
	static const float kMetersPerCentimeter = 0.01f;
	if (scene->mMetaData == nullptr) {
		return 1.0f;
	}

	double doubleFactor = 0.0;
	if (scene->mMetaData->Get("UnitScaleFactor", doubleFactor) && doubleFactor > 0.0) {
		return static_cast<float>(doubleFactor) * kMetersPerCentimeter;
	}
	float floatFactor = 0.0f;
	if (scene->mMetaData->Get("UnitScaleFactor", floatFactor) && floatFactor > 0.0f) {
		return floatFactor * kMetersPerCentimeter;
	}
	return 1.0f;
}

/// <summary>
/// ノードとその子孫を、親が先に来る順で骨として足す。globalTransformsには、モデルの空間での行列を同じ並びで入れる。
/// </summary>
static void AppendBones(const aiNode* node, int32_t parentIndex, SkeletonData* skeleton, std::vector<Matrix4x4>* globalTransforms, std::map<const aiNode*, uint32_t>* nodeToBone, std::map<std::string, uint32_t>* nameToBone) {
	const uint32_t boneIndex = static_cast<uint32_t>(skeleton->bones.size());

	Bone bone;
	bone.name = node->mName.C_Str();
	bone.parentIndex = parentIndex;
	bone.localTransform = ConvertMatrix(node->mTransformation);

	// 行ベクトルに掛けるので、自分の行列の後に親の行列を掛ける。
	Matrix4x4 globalTransform = bone.localTransform;
	if (parentIndex >= 0) {
		globalTransform = bone.localTransform * (*globalTransforms)[parentIndex];
	}
	bone.inverseBindMatrix = Inverse(globalTransform);

	skeleton->bones.push_back(bone);
	globalTransforms->push_back(globalTransform);
	(*nodeToBone)[node] = boneIndex;
	(*nameToBone)[bone.name] = boneIndex;

	for (unsigned int i = 0; i < node->mNumChildren; i++) {
		AppendBones(node->mChildren[i], static_cast<int32_t>(boneIndex), skeleton, globalTransforms, nodeToBone, nameToBone);
	}
}

/// <summary>
/// 頂点が従う骨を1本足す。空きがなければ、一番軽い骨より重いときだけ入れ替える。
/// </summary>
static void AddBoneWeight(VertexSkin* skin, uint32_t boneIndex, float weight) {
	int lightest = 0;
	for (int i = 0; i < kMaxBonesPerVertex; i++) {
		if (skin->weights[i] < skin->weights[lightest]) {
			lightest = i;
		}
	}
	if (weight > skin->weights[lightest]) {
		skin->boneIndices[lightest] = boneIndex;
		skin->weights[lightest] = weight;
	}
}

/// <summary>
/// メッシュの頂点ごとの骨と重みを作り、頂点を保存された姿勢へ運ぶ行列をskinMatricesに、骨の番号で引けるように入れる。
/// 骨を持たないメッシュと、どの骨にも従わない頂点は、メッシュが付いているノードの骨にだけ従わせる。
/// </summary>
static std::vector<VertexSkin> MakeVertexSkins(const aiMesh* mesh, uint32_t meshBoneIndex, const std::vector<Matrix4x4>& globalTransforms, const std::map<std::string, uint32_t>& nameToBone, std::vector<Matrix4x4>* skinMatrices) {
	std::vector<VertexSkin> skins(mesh->mNumVertices);
	*skinMatrices = globalTransforms;

	for (unsigned int i = 0; i < mesh->mNumBones; i++) {
		const aiBone* bone = mesh->mBones[i];
		const auto found = nameToBone.find(bone->mName.C_Str());
		if (found == nameToBone.end()) {
			continue;
		}

		// メッシュの空間の点を骨から見た点に直してから、骨の今の行列でモデルの空間へ運ぶ。
		const uint32_t boneIndex = found->second;
		(*skinMatrices)[boneIndex] = ConvertMatrix(bone->mOffsetMatrix) * globalTransforms[boneIndex];

		for (unsigned int j = 0; j < bone->mNumWeights; j++) {
			const aiVertexWeight& weight = bone->mWeights[j];
			if (weight.mVertexId < mesh->mNumVertices) {
				AddBoneWeight(&skins[weight.mVertexId], boneIndex, weight.mWeight);
			}
		}
	}

	for (VertexSkin& skin : skins) {
		float total = 0.0f;
		for (float weight : skin.weights) {
			total += weight;
		}

		if (total <= 0.0f) {
			skin = VertexSkin();
			skin.boneIndices[0] = meshBoneIndex;
			skin.weights[0] = 1.0f;
			continue;
		}

		// 上限で捨てた分があっても、合わせて1になるようにする。
		for (float& weight : skin.weights) {
			weight /= total;
		}
	}
	return skins;
}

/// <summary>
/// ノードに付いているメッシュを1つ、まとめ先のメッシュの後ろへ足す。
/// </summary>
static void AppendMesh(const aiMesh* mesh, uint32_t meshBoneIndex, const std::vector<Matrix4x4>& globalTransforms, const std::map<std::string, uint32_t>& nameToBone, MeshData* result) {
	std::vector<Matrix4x4> skinMatrices;
	const std::vector<VertexSkin> skins = MakeVertexSkins(mesh, meshBoneIndex, globalTransforms, nameToBone, &skinMatrices);
	const uint32_t firstVertex = static_cast<uint32_t>(result->vertices.size());

	for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
		// 右手座標系の点を、Xの反転で左手座標系にする。
		const Vector3 position = {-mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z};
		Vector3 normal = {0.0f, 1.0f, 0.0f};
		if (mesh->HasNormals()) {
			normal = {-mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z};
		}

		// 従う骨ごとに運んだ結果を、重みで混ぜる。
		MeshVertex vertex = {};
		for (int j = 0; j < kMaxBonesPerVertex; j++) {
			const float weight = skins[i].weights[j];
			if (weight <= 0.0f) {
				continue;
			}
			const Matrix4x4& skinMatrix = skinMatrices[skins[i].boneIndices[j]];
			vertex.position = vertex.position + Transform(position, skinMatrix) * weight;
			vertex.normal = vertex.normal + TransformNormal(normal, skinMatrix) * weight;
		}

		// 拡大が入った行列で運ぶと長さが変わるので、長さを1に戻す。
		if (Length(vertex.normal) > 0.0f) {
			vertex.normal = Normalize(vertex.normal);
		}

		if (mesh->HasTextureCoords(0)) {
			vertex.uv = Vector2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
		}

		result->vertices.push_back(vertex);
		result->skins.push_back(skins[i]);
	}

	for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
		const aiFace& face = mesh->mFaces[i];
		if (face.mNumIndices != 3) {
			continue;
		}
		for (unsigned int j = 0; j < 3; j++) {
			result->indices.push_back(firstVertex + face.mIndices[j]);
		}
	}
}

/// <summary>
/// ノードとその子孫に付いているメッシュを、全部まとめ先へ足す。
/// </summary>
static void AppendNodeMeshes(const aiScene* scene, const aiNode* node, const std::vector<Matrix4x4>& globalTransforms, const std::map<const aiNode*, uint32_t>& nodeToBone, const std::map<std::string, uint32_t>& nameToBone, MeshData* result) {
	const uint32_t boneIndex = nodeToBone.at(node);
	for (unsigned int i = 0; i < node->mNumMeshes; i++) {
		AppendMesh(scene->mMeshes[node->mMeshes[i]], boneIndex, globalTransforms, nameToBone, result);
	}
	for (unsigned int i = 0; i < node->mNumChildren; i++) {
		AppendNodeMeshes(scene, node->mChildren[i], globalTransforms, nodeToBone, nameToBone, result);
	}
}

/// <summary>
/// 最初に見つかった色の画像のパスを返し、ファイルの中に埋め込まれた画像や、見つからない画像なら空を返す。
/// </summary>
static std::filesystem::path FindTexturePath(const aiScene* scene, const std::filesystem::path& modelDirectory) {
	for (unsigned int i = 0; i < scene->mNumMaterials; i++) {
		aiString texturePath;
		if (scene->mMaterials[i]->GetTexture(aiTextureType_DIFFUSE, 0, &texturePath) != aiReturn_SUCCESS) {
			continue;
		}

		// 作った人のPCのパスが入っていることがあるので、書かれたパス、ファイル名だけ、Texturesの中の順に探す。
		const std::filesystem::path written = MakePathFromUtf8(texturePath.C_Str());
		const std::filesystem::path candidates[] = {
		    modelDirectory / written,
		    modelDirectory / written.filename(),
		    modelDirectory / L"Textures" / written.filename(),
		};
		for (const std::filesystem::path& candidate : candidates) {
			if (std::filesystem::is_regular_file(candidate)) {
				return candidate;
			}
		}
	}
	return std::filesystem::path();
}

bool AssimpMeshLoader::Load(const std::filesystem::path& filePath, LoadedModelFile* result) {
	Assimp::Importer importer;

	// 回転の中心などを別のノードに分けられると骨の数が増えるので、1つのノードにまとめさせる。
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

	// 三角形にそろえ、UVの上下とXの反転で逆になる面の向きを、このエンジンに合わせる。
	const unsigned int flags = aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_GenSmoothNormals | aiProcess_LimitBoneWeights | aiProcess_FlipUVs | aiProcess_FlipWindingOrder;
	const aiScene* scene = importer.ReadFile(MakeUtf8FromPath(filePath).c_str(), flags);
	if (scene == nullptr || scene->mRootNode == nullptr || !scene->HasMeshes()) {
		printf("assimpで読めませんでした: %s\n", importer.GetErrorString());
		return false;
	}

	std::vector<Matrix4x4> globalTransforms;
	std::map<const aiNode*, uint32_t> nodeToBone;
	std::map<std::string, uint32_t> nameToBone;
	AppendBones(scene->mRootNode, -1, &result->skeleton, &globalTransforms, &nodeToBone, &nameToBone);

	// 一番上の骨に単位の拡大を掛けて、全体をメートルにそろえる。子の骨の行列は、ファイルの単位のままになる。
	const float metersPerUnit = GetMetersPerUnit(scene);
	const Matrix4x4 unitScale = MakeScaleMatrix({metersPerUnit, metersPerUnit, metersPerUnit});
	result->skeleton.bones[0].localTransform = result->skeleton.bones[0].localTransform * unitScale;
	for (size_t i = 0; i < globalTransforms.size(); i++) {
		globalTransforms[i] = globalTransforms[i] * unitScale;
		result->skeleton.bones[i].inverseBindMatrix = Inverse(globalTransforms[i]);
	}
	AppendNodeMeshes(scene, scene->mRootNode, globalTransforms, nodeToBone, nameToBone, &result->mesh);

	if (result->mesh.vertices.empty() || result->mesh.indices.empty()) {
		return false;
	}

	result->texturePath = FindTexturePath(scene, filePath.parent_path());
	return true;
}

} // namespace KujataEngine
