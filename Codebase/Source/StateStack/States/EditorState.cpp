#include "pch.h"
#include "EditorState.h"
#include "Graphics.h"
#include "Graphics2D.h"
#include "IOHandler.h"

#include "MarchingCubeHandler.h"
#include "MeshObject.h"
#include "AnimationObject.h"
#include "LightSourceObject.h"
#include "ObjectBranch.h"
#include "Mineral.h"
#include "ParticleSystem.h"

std::shared_ptr<GameObject> EditorState::createObject(CreateObjectType type) const
{
	std::shared_ptr<GameObject> ret;
	switch (type)
	{
	case EditorState::CreateObjectType::MarchingCube:
		ret = std::make_shared<MarchingCubeHandler>();
		break;
	case EditorState::CreateObjectType::Mesh:
		ret = std::make_shared<MeshObject>();
		break;
	case EditorState::CreateObjectType::Animation:
		ret = std::make_shared<AnimationObject>();
		break;
	case EditorState::CreateObjectType::Mineral:
		ret = std::make_shared<Mineral>();
		break;
	case EditorState::CreateObjectType::Branch:
		ret = std::make_shared<ObjectBranch>();
		break;
	case EditorState::CreateObjectType::LightSource:
		ret = std::make_shared<LightSourceObject>();
		break;
	case EditorState::CreateObjectType::ParticleSystem:
		ret = std::make_shared<ParticleSystem>();
		break;
	}
	return ret;
}

ObjectNode* EditorState::rayPickObject_recursive(ObjectNode* node, float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float4x4 globalMatrix)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
		return nullptr;

	ObjectNode* retNode = nullptr;
	GameObject* obj = static_cast<GameObject*>(node);

	// Get matrices
	float4x4 mWorld = obj->getMatrix();
	float4x4 mInvWorld = mWorld.Invert();
	float4x4 mInvTraWorld = mInvWorld.Transpose();
	// Transform to local space
	float3 lrayPos = float3::Transform(rayPosition, mInvWorld);
	float3 lrayPosDest = float3::Transform(rayPosition + rayDirection * distance, mInvWorld);
	float3 lrayDir = lrayPosDest - lrayPos;
	float lrayDistance = lrayDir.Length();
	lrayDir /= lrayDistance;
	// local raycast
	{
		float3 lIntersectionPosition, lIntersectionNormal;
		if (obj->raycast_localSpace(lrayPos, lrayDir, lrayDistance, lIntersectionPosition, lIntersectionNormal))
		{
			// position
			intersectionPosition = float3::Transform(lIntersectionPosition, mWorld);
			// normal
			intersectionNormal = float3::TransformNormal(lIntersectionNormal, mInvTraWorld);
			intersectionNormal.Normalize();
			// distance
			distance = (intersectionPosition - rayPosition).Length();
			retNode = obj;
		}
	}

	// child raycasts
	for (size_t i = 0; i < obj->getChildCount(); i++)
	{
		float3 lIntersectionPosition, lIntersectionNormal;
		ObjectNode* childRetNode = rayPickObject_recursive(obj->getChildren()[i].get(), lrayPos, lrayDir, lrayDistance, lIntersectionPosition, lIntersectionNormal, globalMatrix);
		if (childRetNode != nullptr) {
			// position
			intersectionPosition = float3::Transform(lIntersectionPosition, mWorld);
			// normal
			intersectionNormal = float3::TransformNormal(lIntersectionNormal, mInvTraWorld);
			intersectionNormal.Normalize();
			// distance
			distance = (intersectionPosition - rayPosition).Length();

			retNode = childRetNode;
		}
	}

	return retNode;
}

void EditorState::pickObjectSelection()
{
	float3 rayPos = getEditorCamera().getPosition();
	float3 rayDir(0, 0, 1);
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	float2 mouseCoord;
	if (IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE) {
		// pick middle of screen
		rayDir = getEditorCamera().getForward();
		mouseCoord = float2(0.5f * clientSize.x, 0.5f * clientSize.y); // middle of screen
	}
	else if (IO::get()->getMouseMode() == DirectX::Mouse::MODE_ABSOLUTE) {
		// pick mouse ray
		DirectX::XMINT2 mousePos = IO::get()->getMouseCoordinates();
		rayDir = getEditorCamera().getPickingVector(float2((float)mousePos.x / clientSize.x, (float)mousePos.y / clientSize.y));
		mouseCoord = float2((float)mousePos.x, (float)mousePos.y);
	}

	// raycast root node
	float distance = 999;
	float3 intersectionPosition, intersectionNormal;
	ObjectNode* pickedNode = rayPickObject_recursive(m_objectRoot.get(), rayPos, rayDir, distance, intersectionPosition, intersectionNormal, float4x4::Identity);
	if (pickedNode != nullptr) {
		selectObject(pickedNode);
	}
	// raycast light icons
	AbsolutePosition iconRect = m_lightIcon_pointlight->getAbsolutePositon();
	float2 iconHalfSize = float2(iconRect.m_width, iconRect.m_height) / 2;
	const std::vector<std::shared_ptr<LightSourceObject>>* lightObjects = m_objectRoot->getGameObjects<LightSourceObject>();
	for (size_t i = 0; i < lightObjects->size(); i++)
	{
		float3 worldLightPos = lightObjects->at(i)->getPosition();
		float2 screenUV;
		if (Graphics::getInstance()->getActiveCamera().getScreenUVFromWorldPosition(worldLightPos, screenUV)) {
			float2 screenCoords = float2(screenUV.x * clientSize.x, screenUV.y * clientSize.y);
			D2D1_RECT_F icon = D2D1::RectF(screenCoords.x - iconHalfSize.x, screenCoords.y - iconHalfSize.y, screenCoords.x + iconHalfSize.x, screenCoords.y + iconHalfSize.y);
			if (mouseCoord.x > icon.left && mouseCoord.x < icon.right &&
				mouseCoord.y > icon.top && mouseCoord.y < icon.bottom) {

				float3 iconPos = worldLightPos;
				float toIconDistance = (worldLightPos - rayPos).Length();
				if (toIconDistance < distance) {
					distance = toIconDistance;
					selectObject(lightObjects->at(i).get());
				}
			}
		}
	}
}

void EditorState::pickFocusPoint()
{
	float3 rayPos = getEditorCamera().getPosition();
	float3 rayDir(0, 0, 1);
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	if (IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE) {
		// pick middle of screen
		rayDir = getEditorCamera().getForward();
	}
	else if (IO::get()->getMouseMode() == DirectX::Mouse::MODE_ABSOLUTE) {
		// pick mouse ray
		DirectX::XMINT2 mousePos = IO::get()->getMouseCoordinates();
		rayDir = getEditorCamera().getPickingVector(float2((float)mousePos.x / clientSize.x, (float)mousePos.y / clientSize.y));
	}

	// raycast root node
	float distance = 999;
	float3 intersectionPosition, intersectionNormal;
	ObjectNode* pickedNode = rayPickObject_recursive(m_objectRoot.get(), rayPos, rayDir, distance, intersectionPosition, intersectionNormal, float4x4::Identity);
	if (pickedNode != nullptr) {
		m_focusPoint.setPosition(intersectionPosition);
		m_focusPoint.lookTo(intersectionNormal);
	}
	// raycast grid plane
	{
		if (rayDir.y != 0) {
			float t = -rayPos.y / rayDir.y;
			if (t > 0 && t < distance) {
				// hit
				intersectionPosition = rayPos + rayDir * t;
				intersectionNormal = float3(0, 1, 0);
				distance = (intersectionPosition - rayPos).Length();

				m_focusPoint.setPosition(intersectionPosition);
				m_focusPoint.lookTo(intersectionNormal);
			}
		}
	}
}

void EditorState::placeObjectAtFocus(ObjectNode* node, bool applyPosition, bool applyRotation)
{
	if (node == nullptr)
		return;
	ObjectNode* parent = node->getParent();
	if (parent == nullptr)
		return;
	float4x4 matrix = parent->getHierarchyMatrix();
	float4x4 invMatrix = matrix.Invert();
	if (applyPosition)
		node->setPosition(float3::Transform(m_focusPoint.getPosition(), invMatrix));
	if (applyRotation)
		node->lookTo(float3::TransformNormal(m_focusPoint.getUp(), invMatrix)); // little bit annoying to work with
}

void EditorState::resetTransformEdit()
{
	m_editTransform_mouseMovement *= 0;
	m_editTransform_snapshot.setPosition(m_selectedObjectNode->getPosition());
	m_editTransform_snapshot.setRotation(m_selectedObjectNode->getRotation());
	m_editTransform_snapshot.setScale(m_selectedObjectNode->getScale());
}

void EditorState::applyTransformEdit()
{
	// apply ghost
	m_selectedObjectNode->setPosition(m_editTransform_ghost.getPosition());
	m_selectedObjectNode->setRotation(m_editTransform_ghost.getRotation());
	m_selectedObjectNode->setScale(m_editTransform_ghost.getScale());
}

void EditorState::abortTransformEdit()
{
	// apply snapshot
	m_selectedObjectNode->setPosition(m_editTransform_snapshot.getPosition());
	m_selectedObjectNode->setRotation(m_editTransform_snapshot.getRotation());
	m_selectedObjectNode->setScale(m_editTransform_snapshot.getScale());
}

Camera& EditorState::getEditorCamera()
{
	return Graphics::getInstance()->getActiveCamera();
}

void EditorState::handleCameraMovement(double dt)
{
	Camera& camera = getEditorCamera();
	IO* io = IO::get();

	// Only update input if mousemode is relative (i.e. not in pause menu)
	if (io->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
	{
		const float movementSpeed = (io->keyDown(DirectX::Keyboard::LeftShift) ? 2.f : 1.f);
		float3 localMovement = float3(
			(float)io->keyDown(DirectX::Keyboard::D) - (float)io->keyDown(DirectX::Keyboard::A),
			(float)io->keyDown(DirectX::Keyboard::Space) - (float)io->keyDown(DirectX::Keyboard::LeftControl),
			(float)io->keyDown(DirectX::Keyboard::W) - (float)io->keyDown(DirectX::Keyboard::S)
		);
		localMovement.Normalize();
		float3 globalMovement;
		globalMovement += camera.getRight() * localMovement.x;
		globalMovement += camera.getUp() * localMovement.y;
		globalMovement += camera.getForward() * localMovement.z;
		camera.move(globalMovement * movementSpeed * (float)dt);

		// Rotation (delta time should not be applied here)
		const float rotationSpeed = 0.0025f;
		DirectX::XMINT2 mouseMovement = io->getMouseMovement();
		float3 rotation = VectorToEulerAngles(camera.getForward());

		if (mouseMovement.x != 0 || mouseMovement.y != 0)
		{
			rotation.y += (mouseMovement.x * rotationSpeed * io->getMouseSensitivity());
			rotation.x += (mouseMovement.y * rotationSpeed * io->getMouseSensitivity());
		}

		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

	}
}

void EditorState::selectObject(ObjectNode* node)
{
	if (m_selectedObjectNode != node) {
		m_selectedObjectNode = node;
	}
}

void EditorState::resetSelection()
{
	m_selectedObjectNode = nullptr;
}

void EditorState::imgui_editor()
{
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();

	float headerHeight = 18;
	float2 panelSize(300, clientSize.y - headerHeight);
	ImGui::SetNextWindowPos(ImVec2(0, headerHeight));
	ImGui::SetNextWindowSize(ImVec2(panelSize.x, panelSize.y));
	ImGuiWindowFlags panelFlags =
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoTitleBar;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
	if (ImGui::Begin("Editor", nullptr, panelFlags)) {
		if (ImGui::BeginCombo("Objects", CreateObjectTypeStrings[(uint8_t)m_selectedObjectType].c_str())) {
			for (size_t i = 0; i < (uint8_t)CreateObjectType::LENGTH; i++)
			{
				bool selected = ((uint8_t)m_selectedObjectType == i);
				if (ImGui::Selectable(CreateObjectTypeStrings[i].c_str(), selected)) {
					m_selectedObjectType = (CreateObjectType)i;
				}
			}
			ImGui::EndCombo();
		}
		if (ImGui::Button("Create")) {
			std::shared_ptr<GameObject> obj = createObject(m_selectedObjectType);
			if (m_selectedObjectNode != nullptr) {
				m_selectedObjectNode->addChild(obj); // add to selected object
			}
			else {
				m_objectRoot->addChild(obj); // add to root node
			}
			// place at focus point
			placeObjectAtFocus(obj.get(), true, false);
		}
		ImGui::Separator();
		ObjectNode* selection = m_selectedObjectNode;
		if (ImGui::ListBoxHeader("##ObjectTree", ImVec2(panelSize.x - 20, panelSize.y - 100))) {
			m_objectRoot->imgui_tree(selection);
			ImGui::ListBoxFooter();
		}
		if (selection != m_selectedObjectNode)
			selectObject(selection);
	}
	ImGui::End();
	if (ImGui::Begin("Object Properties")) {
		if (m_selectedObjectNode != nullptr) {
			static_cast<GameObject*>(m_selectedObjectNode)->imgui_edit();
		}
	}
	ImGui::End();
	ImGui::PopStyleVar();
}

EditorState::EditorState() : StateItem("EditorState")
{
}

EditorState::~EditorState()
{
	Graphics::getInstance()->setEditorBackgroundAndGrid(false);
}

void EditorState::init()
{
	getEditorCamera().setPosition(float3(0, 1, 0));

	m_objectRoot = std::make_shared<ObjectRoot>();

	m_middlePointerBrush = std::make_shared<DynamicBrush>();
	m_middlePointerBrush->createSolidBrush(0xffffff);

	m_lightIcon_pointlight = std::make_shared<SVGLoader>(GridPosition(float2(), float2(1.f) * 50.f), L"pointlight.svg");
	m_lightIcon_spotlight = std::make_shared<SVGLoader>(GridPosition(float2(), float2(1.f) * 50.f), L"spotlight.svg");
}

void EditorState::destruct()
{
}

void EditorState::update(double dt)
{
	m_objectRoot->update(dt);

	imgui_editor();

	if (m_editorStateType == EditorStateType::Default) {

		// lock/unlock mouse
		if (IO::get()->keyPressed(DirectX::Keyboard::Tab))
		{
			if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
				IO::get()->setMouseModeAbsolute();
			else
				IO::get()->setMouseModeRelative();
		}
		if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
			pop_one(false);

		// update camera movement (only moves in mouse relative)
		handleCameraMovement(dt);

		if (m_selectedObjectNode != nullptr) {
			// move selected object to focus pointer
			if (IO::get()->keyPressed(DirectX::Keyboard::P)) {
				placeObjectAtFocus(m_selectedObjectNode, true, false);
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::O)) {
				placeObjectAtFocus(m_selectedObjectNode, false, true);
			}

			// delete selection on key press
			if (m_selectedObjectNode != m_objectRoot.get() && IO::get()->keyPressed(DirectX::Keyboard::Delete)) {
				m_selectedObjectNode->getParent()->removeChild(m_selectedObjectNode);
				resetSelection();
			}
		}

		// Focus Point Picking
		if (IO::get()->mousePressed(IO::RIGHT))
			pickFocusPoint();
		// Selection Picking
		if (IO::get()->mousePressed(IO::MIDDLE))
			pickObjectSelection();

		if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE) {
			if (m_selectedObjectNode != nullptr) {
				if (IO::get()->keyPressed(DirectX::Keyboard::G)) {
					m_editorStateType = EditorStateType::EditTransformation;
					m_editTransformType = EditTransformType::Translation;
				}
				if (IO::get()->keyPressed(DirectX::Keyboard::R)) {
					m_editorStateType = EditorStateType::EditTransformation;
					m_editTransformType = EditTransformType::Rotation;
				}
				if (IO::get()->keyPressed(DirectX::Keyboard::S)) {
					m_editorStateType = EditorStateType::EditTransformation;
					m_editTransformType = EditTransformType::Scale;
				}
				if (m_editorStateType == EditorStateType::EditTransformation) {
					// On begin edit transform
					IO::get()->setMouseModeRelative();
					resetTransformEdit();
				}
			}
		}
	}
	else if (m_editorStateType == EditorStateType::EditTransformation) {
		if (m_selectedObjectNode != nullptr) {
			bool snapping = IO::get()->keyDown(DirectX::Keyboard::LeftShift);
			float4x4 objectToWorldSpace = m_selectedObjectNode->getParentHierarchyMatrix();
			float4x4 worldToObjectSpace = objectToWorldSpace.Invert();

			Camera& camera = getEditorCamera();
			float2 mouseMovement = float2((float)IO::get()->getMouseMovement().x, (float)IO::get()->getMouseMovement().y);
			m_editTransform_mouseMovement += mouseMovement;
			float3 mouseVector = camera.getUp() * -m_editTransform_mouseMovement.y + camera.getRight() * m_editTransform_mouseMovement.x;

			m_editTransform_ghost = m_editTransform_snapshot; // reset ghost
			if (m_editSpaceType == TransformSpaceType::ObjectSpace) {
				float3 editingWorldAxis = float3::TransformNormal(m_editing_Axis, m_selectedObjectNode->getMatrix() * objectToWorldSpace);
				editingWorldAxis.Normalize();
				float axisFactor = mouseVector.Dot(editingWorldAxis);
				if (m_editTransformType == EditTransformType::Translation) {
					const float movementSpeed = 0.005f;
					float3 movement = m_editing_Axis * axisFactor * movementSpeed;
					if (snapping) {
						const float snapStep = 1.f;
						movement.x = round(movement.x / snapStep) * snapStep;
						movement.y = round(movement.y / snapStep) * snapStep;
						movement.z = round(movement.z / snapStep) * snapStep;
					}
					m_editTransform_ghost.setPosition(m_editTransform_snapshot.getPosition() + movement);
				}
				else if (m_editTransformType == EditTransformType::Rotation) {
					const float rotateSpeed = 0.005f;
					float angle = axisFactor * rotateSpeed;
					if (snapping) {
						const float rotStep = DegreeToRadian(15.f);
						angle = round(angle / rotStep) * rotStep;
					}
					DirectX::SimpleMath::Quaternion newRot = DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(m_editing_Axis, angle) * m_editTransform_snapshot.getRotation();
					m_editTransform_ghost.setRotation(newRot);
				}
				else if (m_editTransformType == EditTransformType::Scale) {
					const float scalingSpeed = 0.005f;
					float3 scaling = m_editing_Axis * axisFactor * scalingSpeed;
					if (snapping) {
						const float snapStep = 0.2f;
						scaling.x = round(scaling.x / snapStep) * snapStep;
						scaling.y = round(scaling.y / snapStep) * snapStep;
						scaling.z = round(scaling.z / snapStep) * snapStep;
					}
					float3 newScale = m_editTransform_snapshot.getScale() * (float3(1.f) + scaling);
					m_editTransform_ghost.setScale(newScale);
				}
				// show translation axis (object space)
				float3 selectedObjectWorldPosition = float3::Transform(m_selectedObjectNode->getPosition(), objectToWorldSpace);
				Graphics::getInstance()->debugDraw_line(
					selectedObjectWorldPosition - editingWorldAxis * 100,
					selectedObjectWorldPosition + editingWorldAxis * 100,
					float3(abs(m_editing_Axis.x), abs(m_editing_Axis.y), abs(m_editing_Axis.z))
				);
			}
			else if (m_editSpaceType == TransformSpaceType::WorldSpace) {
				float axisFactor = mouseVector.Dot(m_editing_Axis);
				if (m_editTransformType == EditTransformType::Translation) {
					const float movementSpeed = 0.005f;
					float3 movement = m_editing_Axis * axisFactor * movementSpeed;
					if (snapping) {
						const float snapStep = 1.f;
						movement.x = round(movement.x / snapStep) * snapStep;
						movement.y = round(movement.y / snapStep) * snapStep;
						movement.z = round(movement.z / snapStep) * snapStep;
					}
					float3 localMovement = float3::Transform(movement, worldToObjectSpace) - float3::Transform(float3(0, 0, 0), worldToObjectSpace);
					m_editTransform_ghost.setPosition(m_editTransform_snapshot.getPosition() + localMovement);
				}
				else if (m_editTransformType == EditTransformType::Rotation) {
					const float rotateSpeed = 0.005f;
					float angle = axisFactor * rotateSpeed;
					if (snapping) {
						const float rotStep = DegreeToRadian(15.f);
						angle = round(angle / rotStep) * rotStep;
					}
					float3 localRotAxis = float3::TransformNormal(m_editing_Axis, worldToObjectSpace);
					localRotAxis.Normalize();
					DirectX::SimpleMath::Quaternion newRot = m_editTransform_snapshot.getRotation() * DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(localRotAxis, angle);
					m_editTransform_ghost.setRotation(newRot);
				}
				// show translation axis (world space)
				float3 selectedObjectWorldPosition = float3::Transform(m_selectedObjectNode->getPosition(), objectToWorldSpace);
				Graphics::getInstance()->debugDraw_line(
					selectedObjectWorldPosition - m_editing_Axis * 100,
					selectedObjectWorldPosition + m_editing_Axis * 100,
					float3(abs(m_editing_Axis.x), abs(m_editing_Axis.y), abs(m_editing_Axis.z))
				);
			}
			// apply ghost transform
			applyTransformEdit();

			if (IO::get()->keyPressed(DirectX::Keyboard::Tab)) {
				// loop types
				m_editSpaceType = (TransformSpaceType)(((int)m_editSpaceType + 1) % (int)TransformSpaceType::LENGTH);
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::Escape) || IO::get()->mousePressed(IO::RIGHT)) {
				// Abort edit
				IO::get()->setMouseModeAbsolute();
				m_editorStateType = EditorStateType::Default;
				m_editTransform_mouseMovement *= 0;
				abortTransformEdit();
			}
			if (IO::get()->mousePressed(IO::LEFT)) {
				// Apply edit and return to default state
				IO::get()->setMouseModeAbsolute();
				m_editorStateType = EditorStateType::Default;
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::X)) {
				// Apply edit & switch to X axis
				m_editing_Axis = float3(1, 0, 0);
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::Y)) {
				// Apply edit & switch to Y axis
				m_editing_Axis = float3(0, 1, 0);
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::Z)) {
				// Apply edit & switch to Z axis
				m_editing_Axis = float3(0, 0, 1);
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::G)) {
				// Apply edit & switch to translation
				m_editTransformType = EditTransformType::Translation;
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::R)) {
				// Apply edit & switch to rotation
				m_editTransformType = EditTransformType::Rotation;
				resetTransformEdit();
			}
			if (IO::get()->keyPressed(DirectX::Keyboard::S)) {
				// Apply edit & switch to scaling
				m_editTransformType = EditTransformType::Scale;
				resetTransformEdit();
			}
		}
		else {
			m_editorStateType = EditorStateType::Default;
		}
	}
}

void EditorState::draw()
{
	m_objectRoot->draw();

	Graphics::getInstance()->debugDraw_model(
		"cube.fbx",
		m_focusPoint.getPosition() + m_focusPoint.getForward() * 0.5f * 0.1f,
		m_focusPoint.getRotation(),
		float3(0.1f, 0.1f, 1) * 0.1f,
		float3(1, 0, 0)
	);
}

void EditorState::drawUI()
{
	Graphics2D::BeginDraw();

	// draw light icons
	DirectX::XMINT2 clientSize = Graphics::getInstance()->getClientSize();
	const std::vector<std::shared_ptr<LightSourceObject>>* lightObjects = m_objectRoot->getGameObjects<LightSourceObject>();
	for (size_t i = 0; i < lightObjects->size(); i++)
	{
		LightSourceType type = lightObjects->at(i)->getLightSourceType();
		float3 worldLightPos = lightObjects->at(i)->getPosition();
		float2 screenUV;
		if (Graphics::getInstance()->getActiveCamera().getScreenUVFromWorldPosition(worldLightPos, screenUV)) {
			float2 screenCoords = float2(screenUV.x * clientSize.x, screenUV.y * clientSize.y);
			if (type == LightSourceType::Pointlight)
				m_lightIcon_pointlight->render(D2D1::Matrix3x2F::Translation(screenCoords.x, screenCoords.y));
			else if (type == LightSourceType::Spotlight)
				m_lightIcon_spotlight->render(D2D1::Matrix3x2F::Translation(screenCoords.x, screenCoords.y));
		}
	}

	{ // draw screen center
		float thickness = 1.f;
		float radius = 10.f;
		Graphics2D::SetTransform(D2D1::Matrix3x2F::Translation((float)clientSize.x / 2.f, (float)clientSize.y / 2.f));
		Graphics2D::DrawLine(D2D1::Point2F(-radius, 0), D2D1::Point2F(radius, 0), m_middlePointerBrush->getBrush(), thickness);
		Graphics2D::DrawLine(D2D1::Point2F(0, -radius), D2D1::Point2F(0, radius), m_middlePointerBrush->getBrush(), thickness);
		Graphics2D::SetTransform(D2D1::Matrix3x2F::Identity());
	}
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
}

void EditorState::play()
{
	Graphics::getInstance()->setEditorBackgroundAndGrid(true);
}

void EditorState::pause()
{
	Graphics::getInstance()->setEditorBackgroundAndGrid(false);
}

void EditorState::restart()
{
}
