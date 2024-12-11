#pragma once
#include "StateItem.h"
#include "ObjectRoot.h"
#include "Cursor.h"
#include "SVGLoader.h"
#include "DynamicBrush.h"

class EditorState : public StateItem {
private:
	//EntityScene m_scene;
	std::shared_ptr<ObjectRoot> m_objectRoot;

	const int m_cameraIndex = 0;

	Cursor m_mouse;

	enum class CreateObjectType : uint8_t {
		MarchingCube,
		Mesh,
		Animation,
		Mineral,
		Branch,
		LightSource,
		ParticleSystem,
		LENGTH
	};
	const std::string CreateObjectTypeStrings[(uint8_t)CreateObjectType::LENGTH] = {
		"MarchingCube", "Mesh", "Animation", "Mineral", "Branch", "LightSource", "ParticleSystem"
	};

	CreateObjectType m_selectedObjectType = CreateObjectType::Mesh;

	ObjectNode* m_selectedObjectNode = nullptr;

	Transformation m_focusPoint;

	std::shared_ptr<SVGLoader> m_lightIcon_spotlight;
	std::shared_ptr<SVGLoader> m_lightIcon_pointlight;

	enum class EditorStateType {
		Default,
		EditTransformation
	};
	EditorStateType m_editorStateType = EditorStateType::Default;
	enum class EditTransformType {
		Translation,
		Rotation,
		Scale
	};
	EditTransformType m_editTransformType = EditTransformType::Translation;
	enum class TransformSpaceType {
		ObjectSpace,
		WorldSpace,
		LENGTH
	};
	TransformSpaceType m_editSpaceType = TransformSpaceType::WorldSpace;

	Transformation m_editTransform_snapshot;
	Transformation m_editTransform_ghost;
	float2 m_editTransform_mouseMovement;
	bool m_editingSelectedTransform = false;
	float3 m_editing_Axis = float3(0, 0, 1);

	std::shared_ptr<DynamicBrush> m_middlePointerBrush;

private:
	Camera& getEditorCamera();
	void handleCameraMovement(double dt);

	void selectObject(ObjectNode* node);
	void resetSelection();

	void imgui_editor();

	std::shared_ptr<GameObject> createObject(CreateObjectType type) const;

	ObjectNode* rayPickObject_recursive(ObjectNode* node, float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float4x4 globalMatrix);

	void pickObjectSelection();
	void pickFocusPoint();

	void placeObjectAtFocus(ObjectNode* node, bool applyPosition, bool applyRotation);

	void resetTransformEdit();
	void applyTransformEdit();
	void abortTransformEdit();

public:
	EditorState();
	~EditorState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};