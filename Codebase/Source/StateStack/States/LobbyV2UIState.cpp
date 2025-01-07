#include "pch.h"
#include "LobbyV2UIState.h"
#include "Network.h"
#include "GamePadHandler.h"
#include "UITextFormats.h"
#include "IOHandler.h"
#include "_ShapeLib.h"
#include "AnimationObject.h"

class UILobbyButton : public UIComponent
{
private:
	float m_indentTopLeft = 0.f;
	float m_indentTopRight = 0.f;
	float m_indentBottomLeft = 0.f;
	float m_indentBottomRight = 0.f;

	float m_edgeRadius = 0.f;
	size_t m_edgeQuality = 0;

	float m_shadowOffset = 5.f;

	Color m_frontColor = Color(float3(0.5f), 1.f);
	Color m_shadowColor = Color(float3::Zero, 1.f);
	Color m_textColor = Color(float3::One, 1.f);

	std::wstring m_text;
	std::shared_ptr<TextFormat> m_textFormat;

private:
	void draw(const D2D1::Matrix3x2F& transform) override {};

public:

	void setEdgeIndentation(float indentTopLeft, float indentTopRight, float indentBottomLeft, float indentBottomRight) {
		m_indentTopLeft = indentTopLeft;
		m_indentTopRight = indentTopRight;
		m_indentBottomLeft = indentBottomLeft;
		m_indentBottomRight = indentBottomRight;
	}
	void setEdgeRoundess(float radius = 5.f, size_t quality = 8) {
		m_edgeRadius = radius;
		m_edgeQuality = quality;
	}
	void setShadowOffset(float shadowOffset) { m_shadowOffset = shadowOffset; }
	void setText(std::shared_ptr<TextFormat> textFormat, std::wstring text) {
		m_text = text;
		m_textFormat = textFormat;
	}
	void setColor(Color front, Color shadow, Color text = Color(float3::One, 1.f)) {
		m_frontColor = front;
		m_shadowColor = shadow;
		m_textColor = text;
	}

	void init() {
		UIComponent::clearChildren(); // reset

		D2D1_RECT_F rect = UIComponent::getLocalRect();
		float2 pos(rect.left, rect.top);
		float2 size(rect.right - rect.left, rect.bottom - rect.top);

		const std::vector<float2> shape = ShapeLib::Utility::roundify({
				float2(rect.left + m_indentTopLeft, rect.top),
				float2(rect.right - m_indentTopRight, rect.top),
				float2(rect.right - m_indentBottomRight, rect.bottom),
				float2(rect.left + m_indentBottomLeft, rect.bottom),
			}, m_edgeRadius, m_edgeQuality);

		if (m_shadowOffset > 0.f) { // background shadow
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			UIComponent::addChild(node);
			node->setTranslation(0, m_shadowOffset);
			node->setSolidFillColor(m_shadowColor);
			node->createShape(shape);
		}
		{ // background
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			UIComponent::addChild(node);
			node->setSolidFillColor(m_frontColor);
			node->createShape(shape);
		}
		if (m_text != L"" && m_textFormat) { // text
			std::shared_ptr<Text> node = std::make_shared<Text>(
				GridPosition(rect),
				m_textFormat,
				m_text);
			UIComponent::addChild(node);
			node->setColor(m_textColor);
		}
	}

	UILobbyButton(GridPosition position = GridPosition()) {
		UIComponent::setGridPosition(position);
	}
};

LobbyV2UIState::LobbyV2UIState() : StateItem("LobbyV2UIState")
{
	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_backgroundTexture = TextureRepository::getInstance()->get("mine.png", false);

	m_sceneRoot.load_rootScene("CharacterOverview");

	m_UIRoot = std::make_shared<UIGroup>();

	// Back Button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), UITextFormats::GetFormat(UITextFormats::Button), L"BACK", 10.0f);
	m_UIRoot->addChild(m_backButton);

	{ // Cam orbit hitbox
		std::shared_ptr<UIEllipse> camOrbitHitbox = std::make_shared<UIEllipse>(GridPosition(float2(0, 0), float2(screenSize.x * 0.30f, screenSize.y * 0.70f), HorAlign::Center, VerAlign::Center));
		camOrbitHitbox->setTranslation(screenSize.x * 0.77f, screenSize.y * 0.55f);
		m_UIRoot->addChild(camOrbitHitbox);
		m_camOrbitHitbox = camOrbitHitbox;
		//camOrbitHitbox->setSolidFillColor(Color(float3::One, 0.25f)); // DEBUG show hitbox
		camOrbitHitbox->setSolidFillColor(UIPalette::Transparent);
	}

	// Used to create new local scope parents
	auto fNewParentScope = [](std::shared_ptr<UIGroup>& previousParent) -> std::shared_ptr<UIGroup> {
		std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
		previousParent->addChild(group);
		return group;
		};

	// Color Picker
	{
		std::shared_ptr<UIGroup> parent = fNewParentScope(m_UIRoot);
		parent->setTranslation(float2(screenSize.x, 0) + float2(-129.f - 60.f, 129.f + 60.f));
		{ // Bounding Area
			float radius = 300.f;
			float2 pos(0, 0);
			float2 size(radius * 2, radius * 2);
			std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
			parent->addChild(node);
			node->setSolidFillColor(UIPalette::Transparent);
			//node->setSolidFillColor(Color(float3(1.f), 0.25f)); // DEBUG show hitbox
			m_colorPickerBoundingArea = node;
		}
		{ // minerals
			for (size_t i = 0; i < (int)ShapeLib::Mineral::ColorType::LENGTH; i++)
			{
				ColorPickerShard shard;

				float angle = (float)i / (float)ShapeLib::Mineral::ColorType::LENGTH * DirectX::XM_2PI;
				angle -= DirectX::XM_PIDIV2; // start at top, goes clockwise
				angle += (0.5f * DirectX::XM_2PI / (int)ShapeLib::Mineral::ColorType::LENGTH); // small offset in angle. Looks cooler.
				constexpr float partScale = 60.f;
				constexpr float radiusOffset = partScale / 3 + 54.f;
				// group
				std::shared_ptr<UIGroup> shardGroup = fNewParentScope(parent);
				shard.shardGroup = shardGroup;
				shardGroup->setTranslation(float2(cos(angle), sin(angle)) * radiusOffset);
				shardGroup->setRotation(RadianToDegree(angle + DirectX::XM_PIDIV2));
				{ // bounding box
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					shardGroup->addChild(node);
					//node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, partScale));
					float v = 0.5f * DirectX::XM_2PI / (int)ShapeLib::Mineral::ColorType::LENGTH;
					node->createShape({
						float2(0, radiusOffset),
						float2(-sin(v) * (radiusOffset + 60.f), -60.f),
						float2(sin(v) * (radiusOffset + 60.f), -60.f),
						});
					//node->setSolidFillColor(Color(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB(), 0.5f)); // DEBUG show hitbox
					node->setSolidFillColor(UIPalette::Transparent);
					shard.boundingBox = node; // use for intersection tests
				}
				{ // shard visual
					// container
					std::shared_ptr<UIGroup> partGroup = fNewParentScope(shardGroup);
					shard.partGroup = partGroup;
					// parts
					{ // highlight
						float2 size = float2(250.f);
						D2D1_RECT_F rect = moveRect(D2D1::RectF(-size.x / 2, -size.y / 2, size.x / 2, size.y / 2), float2(0, 30.f));
						std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(rect));
						partGroup->addChild(node);
						float3 mixColor;
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB();
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB();
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB();
						mixColor /= 3.f;
						std::vector<D2D1_GRADIENT_STOP> gradientVec;
						for (size_t i = 0; i < 10; i++) {
							float x = (float)i / 9;
							float attenuation = exp(-3.f * x) * (1.f - x);
							gradientVec.push_back(D2D1::GradientStop(x, D2D1::ColorF(mixColor.x, mixColor.y, mixColor.z, attenuation)));
						}
						node->getFillBrush().createRadialGradient(float2((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2), float2(0.7f * size.x / 2, size.y / 2), float2(0, 0), gradientVec);
						shard.highlight = node;
					}
					{ // Top
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top));
						shard.partTop = node;
					}
					{ // Right
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partRight, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right));
						shard.partRight = node;
					}
					{ // Left
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partLeft, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left));
						shard.partLeft = node;
					}
				}

				m_colorPickerShards.push_back(shard);
			}
		}
		// background
		{
			float radius = 54.f;
			float2 pos(0, 0);
			float2 size(radius * 2, radius * 2);
			std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
			parent->addChild(node);
			node->setSolidFillColor(Color(0x2b212a, 1.0f));
		}
		// palette
		{
			float2 pos(0, 0);
			float2 size(72, 68);
			std::shared_ptr<Image> node = std::make_shared<Image>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), L"color_picker_palette.png");
			parent->addChild(node);
		}
	}

	{ // lobby state
		std::shared_ptr<UIGroup> parent = fNewParentScope(m_UIRoot);
		parent->setTranslation(float2(600, 0) + float2(0, 100));
		{ // header
			float2 headerSize(514, 40);
			{ // background 1
				float2 pos(0, 0);
				std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
				parent->addChild(node);
				node->setTranslation(pos);
				node->getFillBrush().createLinearGradient(float2(-headerSize.x, 0), float2(headerSize.x, 0), {
					{0.0f, D2D1::ColorF(0x3d3546, 1.f)},
					{0.5f, D2D1::ColorF(0x251f25, 1.f)},
					{1.0f, D2D1::ColorF(0x3d3546, 1.f)},
					});
				node->createShape({
					float2(0, headerSize.y / 2),
					float2(headerSize.x - headerSize.y / 2, headerSize.y / 2),
					float2(headerSize.x, headerSize.y),
					float2(-headerSize.x, headerSize.y),
					float2(-headerSize.x + headerSize.y / 2, headerSize.y / 2),
					});
			}
			{ // background 2
				float2 pos(0, 0);
				std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
				parent->addChild(node);
				node->setTranslation(pos);
				node->setSolidFillColor(Color(0x3e3546, 1.f));
				node->createShape({
					float2(0, 0),
					float2(headerSize.x / 2, 0),
					float2(headerSize.x / 2 + headerSize.y, headerSize.y),
					float2(-headerSize.x / 2 - headerSize.y, headerSize.y),
					float2(-headerSize.x / 2, 0),
					});
			}
			{ // title text
				float2 pos(0, 0);
				float2 size = headerSize;
				std::shared_ptr<Text> node = std::make_shared<Text>(
					GridPosition(pos, size, HorAlign::Center, VerAlign::Top),
					UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 35.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
					L"LOBBY NAME");
				parent->addChild(node);
				node->setColor(UIPalette::White);
			}
		}
		{ // Body
			std::shared_ptr<UIGroup> bodyGroup = fNewParentScope(parent);
			bodyGroup->setTranslation(0, 40);

			float outlineSize = 6.f;
			float2 bodyOuterSize(514 * 2, 107);
			float2 bodyInnerSize = bodyOuterSize - float2(outlineSize) * 2;
			float2 cellSize = bodyInnerSize / float2(4, 2);
			{ // background
				float2 pos(0, outlineSize / 2);
				float2 size = bodyOuterSize - float2(outlineSize);
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
				bodyGroup->addChild(node);
				node->setSolidFillColor(Color(0x2b212a, 0.5f));
				node->setSolidOutline(Color(0x7f708a, 1.f), outlineSize);
			}
			{ // seperator line 1
				float2 pos(-bodyInnerSize.x / 2, bodyOuterSize.y / 2);
				float2 size(bodyInnerSize.x, 2);
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
				bodyGroup->addChild(node);
				node->setSolidFillColor(Color(0x3e3546, 1.0f));
			}
			{ // seperator line 2
				float2 pos(cellSize.x * (-2 + 1), outlineSize);
				float2 size(2, bodyInnerSize.y);
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
				bodyGroup->addChild(node);
				node->setSolidFillColor(Color(0x3e3546, 1.0f));
			}
			{ // seperator line 3
				float2 pos(cellSize.x * (-2 + 2), outlineSize);
				float2 size(2, bodyInnerSize.y);
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
				bodyGroup->addChild(node);
				node->setSolidFillColor(Color(0x3e3546, 1.0f));
			}
			{ // seperator line 4
				float2 pos(cellSize.x * (-2 + 3), outlineSize);
				float2 size(2, bodyInnerSize.y);
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
				bodyGroup->addChild(node);
				node->setSolidFillColor(Color(0x3e3546, 1.0f));
			}
			{ // Players
				for (int i = 0; i < m_playerUIs.size(); i++)
				{
					PlayerUI& playerUI = m_playerUIs[i];
					std::shared_ptr<UIGroup> group = fNewParentScope(bodyGroup);
					playerUI.group = group;
					int columnI = i % 4;
					int rowI = i / 4;
					group->setTranslation((-2 + columnI) * cellSize.x, outlineSize + (0.5f + rowI) * cellSize.y);
					{ // checkbox
						float2 pos(10, 0);
						float2 size(27, 27);
						std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
						group->addChild(node);
						playerUI.checkboxRectangle = node;
						node->setSolidFillColor(UIPalette::DarkPurple);
						node->setSolidOutline(UIPalette::White, 3.f);
						node->setRoundness(2.f);
					}
					{ // icon
						float2 pos(10 + 27 / 2, 0);
						float2 size(16, 16);
						std::shared_ptr<Image> node = std::make_shared<Image>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), L"");
						group->addChild(node);
						playerUI.checkboxIcon = node;
					}
					{ // color
						float2 pos(10 + 27 + 10, 0);
						float2 size(17, 17);
						std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
						group->addChild(node);
						playerUI.colorEllipse = node;
						node->setSolidFillColor(UIPalette::Black);
						node->setSolidOutline(UIPalette::White, 3.f);
					}
					{ // name
						float2 pos(10 + 27 + 10 + 17 + 10, 0);
						float2 size = cellSize;
						std::shared_ptr<Text> node = std::make_shared<Text>(
							GridPosition(pos, size, HorAlign::Left, VerAlign::Center),
							UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"NAME");
						group->addChild(node);
						playerUI.nameText = node;
						node->setColor(UIPalette::White);
					}
					{ // add bot button
						std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(group);
						buttonGroup->setVisibility(false);
						playerUI.addBotButtonGroup = buttonGroup;
						{ // background
							float2 pos(10 + 27 + 10, 0);
							float2 size(90, 27);
							std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
							buttonGroup->addChild(node);
							playerUI.addBotButtonBoundingBox = node;
							node->setSolidFillColor(Color(0x2b3c75, 1.f));
							node->setRoundness(5.f);
						}
						{ // front cover
							float2 pos(10 + 27 + 10, -2);
							float2 size(90, 27 - 4);
							std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center));
							buttonGroup->addChild(node);
							node->setSolidFillColor(Color(0x2d71b7, 1.f));
							node->setRoundness(5.f);
						}
						{ // text
							float2 pos(10 + 27 + 10, -2);
							float2 size(90, 27 - 4);
							std::shared_ptr<Text> node = std::make_shared<Text>(
								GridPosition(pos, size, HorAlign::Left, VerAlign::Center),
								UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
								L"ADD BOT");
							buttonGroup->addChild(node);
							node->setColor(UIPalette::White);
						}
					}
				}
			}
		}
	}
	{ // setup tabs
		std::shared_ptr<UIGroup> parent = fNewParentScope(m_UIRoot);
		parent->setTranslation(float2(600, 0) + float2(0, 300));
		float2 bodySize(1088, 663);
		float indent = 33.f;
		{ // background
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			parent->addChild(node);
			node->setSolidFillColor(Color(0x2b212a, 0.5f));
			node->createShape({
				float2(bodySize.x / 2 - indent, 0),
				float2(bodySize.x / 2, indent),
				float2(bodySize.x / 2, bodySize.y - indent),
				float2(bodySize.x / 2 - indent, bodySize.y),
				float2(-bodySize.x / 2 + indent, bodySize.y),
				float2(-bodySize.x / 2, bodySize.y - indent),
				float2(-bodySize.x / 2, indent),
				float2(-bodySize.x / 2 + indent, 0),
				});
		}
		{ // background 1
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			parent->addChild(node);
			node->setSolidFillColor(Color(0x3e3546, 1.f));
			node->createShape({
				float2(bodySize.x / 2 - indent, 0),
				float2(bodySize.x / 2 - indent / 2, indent / 2),
				float2(-bodySize.x / 2 + indent / 2, indent / 2),
				float2(-bodySize.x / 2 + indent, 0),
				});
		}
		{ // background 2
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			parent->addChild(node);
			node->getFillBrush().createLinearGradient(float2(-bodySize.x / 2, 0), float2(bodySize.x / 2, 0), {
				{0.0f, D2D1::ColorF(0x3e3546, 1.f)},
				{0.5f, D2D1::ColorF(0x251f25, 1.f)},
				{1.0f, D2D1::ColorF(0x3e3546, 1.f)},
				});
			node->createShape({
				float2(bodySize.x / 2 - indent / 2, bodySize.y - indent / 2),
				float2(bodySize.x / 2 - indent, bodySize.y),
				float2(-bodySize.x / 2 + indent, bodySize.y),
				float2(-bodySize.x / 2 + indent / 2, bodySize.y - indent / 2),
				});
		}
		{ // setup body
			std::shared_ptr<UIGroup> contentGroup = fNewParentScope(parent);
			D2D1_RECT_F contentRect = insetRect(D2D1::RectF(-bodySize.x / 2, 0, bodySize.x / 2, bodySize.y), indent / 2);
			D2D1_RECT_F headerRect = insetRect(D2D1::RectF(contentRect.left, contentRect.top, contentRect.right, contentRect.top + 70.f), 5.f);
			D2D1_RECT_F toolInfoRect = insetRect(D2D1::RectF(contentRect.left, headerRect.bottom, contentRect.left + 300.f, contentRect.bottom), 5.f);
			D2D1_RECT_F toolDescRect = insetRect(D2D1::RectF(toolInfoRect.right, headerRect.bottom, contentRect.right, headerRect.bottom + 120.f), 5.f);
			D2D1_RECT_F toolListRect = insetRect(D2D1::RectF(toolInfoRect.right, toolDescRect.bottom, contentRect.right, contentRect.bottom), 5.f);
			{ // tool header
				{ // DEBUG rect
					//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(headerRect));
					//contentGroup->addChild(node);
					//node->setSolidFillColor(UIPalette::BlackPurple);
				}
				{ // tool name
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(float2(), float2(200.f, 30.f), HorAlign::Center, VerAlign::Bottom),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 30.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"TOOL NAME");
					contentGroup->addChild(node);
					node->setTranslation((toolInfoRect.right + toolInfoRect.left) / 2, headerRect.bottom - 10.f);
					node->setColor(Color(0xf79617, 1.f));
				}
				{ // divider
					D2D1_RECT_F rect = D2D1::RectF(headerRect.left + 15.f, headerRect.bottom - 5.f, headerRect.right - 15.f, headerRect.bottom);
					std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(rect));
					contentGroup->addChild(node);
					node->setSolidFillColor(Color(0x3e3546, 1.f));
				}
			}
			{ // tool info
				{ // DEBUG rect
					//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(toolInfoRect));
					//contentGroup->addChild(node);
					//node->setSolidFillColor(UIPalette::White);
				}

				D2D1_RECT_F iconRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 10.f);
				{ // background for icon
					std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(iconRect));
					contentGroup->addChild(node);
					node->setSolidFillColor(Color(0x2b212a, 1.f));
					node->setSolidOutline(UIPalette::White, 15.f);
					node->setRoundness(15.f);
				}
				{ // icon
					std::shared_ptr<Image> node = std::make_shared<Image>(GridPosition(insetRect(iconRect, 30.f)));
					contentGroup->addChild(node);
					node->load(L"icon_pickaxe.png");
				}
				{ // stats
					D2D1_RECT_F statsRect = insetRect(D2D1::RectF(toolInfoRect.left, iconRect.bottom + 5.f, toolInfoRect.right, toolInfoRect.bottom), 20.f);
					D2D1_RECT_F damageStatRect = D2D1::RectF(statsRect.left, statsRect.top, statsRect.right, statsRect.top + 25.f);
					D2D1_RECT_F speedStatRect = moveRect(damageStatRect, float2(0, 25.f + 5.f));
					{ // damage stat
						{ // text
							std::shared_ptr<Text> node = std::make_shared<Text>(
								GridPosition(damageStatRect),
								UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
								L"DAMAGE");
							contentGroup->addChild(node);
							node->setColor(UIPalette::White);
						}
						{ // pins
							float pinScale = 20.f;
							for (size_t iPin = 0; iPin < 5; iPin++)
							{
								bool isFilled = iPin > 2;
								std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
								contentGroup->addChild(node);
								node->setTranslation(damageStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, damageStatRect.top);
								if (isFilled) {
									node->setSolidFillColor(Color(0xb22334, 1.f));
									node->setSolidOutline(Color(0xb22334, 1.f), 3.f);
								}
								else {
									node->setSolidFillColor(Color(0x2b212a, 1.f));
									node->setSolidOutline(Color(0x7f708a, 1.f), 3.f);
								}
								node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
							}
						}
					}
					{ // speed stat
						{ // text
							std::shared_ptr<Text> node = std::make_shared<Text>(
								GridPosition(speedStatRect),
								UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
								L"SPEED");
							contentGroup->addChild(node);
							node->setColor(UIPalette::White);
						}
						{ // pins
							float pinScale = 20.f;
							for (size_t iPin = 0; iPin < 5; iPin++)
							{
								bool isFilled = iPin > 2;
								std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
								contentGroup->addChild(node);
								node->setTranslation(speedStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, speedStatRect.top);
								if (isFilled) {
									node->setSolidFillColor(Color(0xf79617, 1.f));
									node->setSolidOutline(Color(0xf79617, 1.f), 3.f);
								}
								else {
									node->setSolidFillColor(Color(0x2b212a, 1.f));
									node->setSolidOutline(Color(0x7f708a, 1.f), 3.f);
								}
								node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
							}
						}
					}
					{ // special ability
						// TODO
					}
				}
			}
			{ // tool description
				{ // DEBUG rect
					//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(toolDescRect));
					//contentGroup->addChild(node);
					//node->setSolidFillColor(UIPalette::CarrotOrange);
				}
				std::shared_ptr<Text> node = std::make_shared<Text>(
					GridPosition(toolDescRect),
					UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
					L"Tool description");
				contentGroup->addChild(node);
				node->setColor(UIPalette::White);
			}
			{ // tool picker
				{ // DEBUG rect
					//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(toolListRect));
					//contentGroup->addChild(node);
					//node->setSolidFillColor(UIPalette::Black);
				}

				std::shared_ptr<ScrollableList> toolList = std::make_shared<ScrollableList>(GridPosition(toolListRect));
				contentGroup->addChild(toolList);
				m_setupTabToolList = toolList;
				toolList->setEdgePadding(20.f, 20.f, 20.f, 20.f);
				toolList->setItemPadding(30.f);
				toolList->setListSelectable(false);
				{ // items
					for (size_t i = 0; i < 10; i++)
					{
						std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
						D2D1_RECT_F itemRect = D2D1::RectF(0.f, 0.f, 130.f, 130.f);
						itemGroup->setGridPosition(GridPosition(itemRect)); // list need a rect to position items correctly
						toolList->addItem(itemGroup);
						{ // background
							std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(GridPosition(itemRect));
							itemGroup->addChild(node);
							node->setSolidFillColor(Color(0x2b212a, 1.f));
							node->setSolidOutline(UIPalette::White, 15.f);
							node->setRoundness(10.f);
						}
						{ // icon
							std::shared_ptr<Image> node = std::make_shared<Image>(GridPosition(insetRect(itemRect, 20.f)));
							itemGroup->addChild(node);
							node->load(L"icon_shovel.png");
						}
					}
				}
			}
		}
		{ // footer
			float footWidth = 682.f;
			float footIndent = 33.f;
			std::shared_ptr<UIGroup> footerGroup = fNewParentScope(parent);
			footerGroup->setTranslation(0, bodySize.y - indent / 2 + footIndent);
			{ // background
				std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
				footerGroup->addChild(node);
				node->setSolidFillColor(Color(0x3e3546, 1.f));
				node->createShape({
					float2(footWidth / 2, -footIndent),
					float2(footWidth / 2 - footIndent, 0),
					float2(-footWidth / 2 + footIndent, 0),
					float2(-footWidth / 2, -footIndent),
					});
			}
			std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
			const float buttonIndent = 20.f;
			const float shadowOffset = 6.f;
			const float buttonOffsetX = -5.f;
			float nodePositionX = 0.f; // half width of all buttons
			{ // LB button
				float2 size(54.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset / 2);

				std::shared_ptr<UILobbyButton> button = std::make_shared<UILobbyButton>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				button->setTranslation(pos);
				button->setEdgeIndentation(0.f, buttonIndent, buttonIndent, 0.f);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(0.f);
				button->setColor(Color(0x625565, 1.f), UIPalette::Transparent, UIPalette::White);
				button->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"LB");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Settings button
				float2 size(131.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UILobbyButton> button = std::make_shared<UILobbyButton>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Settings] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(0.f, 0.f, buttonIndent, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0x2d71b7, 1.f), Color(0x2b3c75, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"SETTINGS");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Damage button
				float2 size(123.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UILobbyButton> button = std::make_shared<UILobbyButton>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Damage] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, 0.f, 0.f, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"DAMAGE");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Movement button
				float2 size(157.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UILobbyButton> button = std::make_shared<UILobbyButton>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Movement] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, buttonIndent, 0.f, 0.f);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"MOVEMENT");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Melee button
				float2 size(93.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UILobbyButton> button = std::make_shared<UILobbyButton>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Melee] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(0.f, 0.f, buttonIndent, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"MELEE");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // RB button
				float2 size(54.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset / 2);

				std::shared_ptr<UILobbyButton> button = std::make_shared<UILobbyButton>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, 0.f, 0.f, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(0.f);
				button->setColor(Color(0x625565, 1.f), UIPalette::Transparent, UIPalette::White);
				button->setText(UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"RB");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			buttonGroup->setTranslation(-(nodePositionX - buttonOffsetX) / 2, 0); // move all button back with half width of total width. Will center all buttons.
		}
	}
}

void LobbyV2UIState::init()
{
}

void LobbyV2UIState::destruct()
{
}

void LobbyV2UIState::update(double dt)
{
	CommonMenuFoundation::update(dt);

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyCom& lobbyCom = lobbyManager.getLobby();

	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	const LobbySettings& incomingLobbySettings = lobbyCom.getLobbySettings();
	const std::vector<LobbyPlayerInfo>& playerInfos = lobbyCom.getLobbyPlayers();

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		// Request to leave lobby
		lobbyManager.leaveLobby();
		pop_one(false);
	}

	if (!lobbyManager.isConnectedToLobby()) {
		// In wrong state, pop back one.
		pop_one(false);
	}

	m_sceneRoot.update(dt);

	if (!m_setupCharacter) {
		const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
		if (objects.size() > 0) {
			const std::shared_ptr<AnimationObject>& obj = objects[0];
			if (obj->getAnimation().isLoaded()) {
				m_setupCharacter = true;
				obj->getAnimation().setAnimation(4);
				Color col = ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(m_colorPicker_selected), ShapeLib::Mineral::PartType::Right);
				obj->getAnimation().setColor(col.getRGB());
			}
		}
	}


	// color picker shards interaction
	bool isWithinColorPicker = m_colorPickerBoundingArea->checkMouseIntersection();
	m_colorPickerAnim = Clamp<float>(m_colorPickerAnim + (float)dt * (isWithinColorPicker ? 1 : -1), 0, m_colorPickerAnimMax);
	for (int i = 0; i < m_colorPickerShards.size(); i++)
	{
		ColorPickerShard& shard = m_colorPickerShards[i];
		bool isSelected = (i == m_colorPicker_selected);
		bool isHovered = shard.boundingBox->checkMouseIntersection();

		// movement
		bool shardActive = (m_colorPickerAnim > (0.5f + i) * (m_colorPickerAnimMax / m_colorPickerShards.size()));
		float desiredPos = (shardActive ? (isHovered ? -2 * 60.f / 3 - 15.f - 10.f : -2 * 60.f / 3 - 15.f) : 0);
		shard.vel += (desiredPos - shard.pos) * (float)dt * 250.f;
		shard.pos += shard.vel * (float)dt;
		shard.vel += (0.f - shard.vel) * (1.f - pow(0.00001f, dt)); // decrease velocity
		shard.partGroup->setScale(Saturate(Map(shard.pos, -2 * 60.f / 3 - 15.f, 0, 1.f, 0.7f)));
		if (shard.pos > 0.f) {
			shard.pos = 0.f;
			shard.vel = 0.f;
		}
		shard.partGroup->setTranslation(shard.partGroup->getTranslation().x, shard.pos);
		// selection
		if (isHovered && IO::mousePressed(IO::LEFT)) {
			m_colorPicker_selected = (isSelected ? m_colorPicker_selected : i);

			// update mole color
			const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
			if (objects.size() > 0) {
				const std::shared_ptr<AnimationObject>& obj = objects[0];
				if (obj->getAnimation().isLoaded()) {
					Color col = ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(m_colorPicker_selected), ShapeLib::Mineral::PartType::Right);
					obj->getAnimation().setColor(col.getRGB());
				}
			}
		}
		{ // selected highlight behaviour
			shard.highlightOpacity += ((isSelected ? 1.f : 0.f) - shard.highlightOpacity) * (1.f - pow(0.0001f, dt));
			shard.highlight->getFillBrush().setOpacity(shard.highlightOpacity);

			float3 topCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
			shard.partTop->setSolidFillColor(Color(topCol, 1.f));
			float3 rightCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
			shard.partRight->setSolidFillColor(Color(rightCol, 1.f));
			float3 leftCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
			shard.partLeft->setSolidFillColor(Color(leftCol, 1.f));
		}
	}

	// update lobby players
	for (int i = 0; i < MAX_PLAYERS_LOBBY; i++)
	{
		PlayerUI& playerUI = m_playerUIs[i];
		playerUI.addBotButtonGroup->setVisibility(false);
		if (i < playerInfos.size()) {
			const LobbyPlayerInfo& playerInfo = playerInfos[i];
			bool isLocalPlayer = (playerInfo.m_steamId == Network::getInstance()->getSteamId());
			if (playerInfo.m_isBot)
				playerUI.setState(PlayerUI::State::Bot);
			else
				playerUI.setState(playerInfo.m_readyState ? PlayerUI::State::Ready : PlayerUI::State::NotReady);
			playerUI.setColor(playerInfo.m_teamColor);
			if (playerUI.nameText->getText() != playerInfo.m_name)
				playerUI.nameText->setText(wstr2str(playerInfo.m_name));
		}
		else {
			playerUI.setState(PlayerUI::State::Empty);
		}
		playerUI.addBotButtonGroup->setVisibility(i == playerInfos.size()); // first empty shall have add bot button

		if (playerUI.addBotButtonBoundingBox->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
			lobbyCom.requestBot();
		}
	}

	// Setup tabs
	for (size_t i = 0; i < m_setupTabButtons.size(); i++)
	{
		const auto& button = m_setupTabButtons[i];
		if (button->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
			m_activeSetupTab = (SetupTabs)i;
		}
	}

	m_setupTabToolList->updateInteraction();

	// Setup perspective
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 cameraPos = float3(-0.204f, 0.299f, 0.768f);
	Quaternion cameraRot = Quaternion(0.021f, 0.930f, -0.053f, 0.364f);
	camera.setPosition(cameraPos);
	camera.setRotation(cameraRot);
	camera.projectionProperties().m_fieldOfView = DegreeToRadian(60.f);

	// handle cam orbit
	if (IO::mousePressed(IO::LEFT) && m_camOrbitHitbox->checkMouseIntersection()) {
		m_camOrbitEnabled = true;
	}
	if (IO::mouseReleased(IO::LEFT))
		m_camOrbitEnabled = false;
	if (m_camOrbitEnabled) {
		float2 mouseMovement = float2(IO::getMouseMovement().x, IO::getMouseMovement().y);
		m_camOrbit += -mouseMovement.x * 0.01f;
		if (m_camOrbit > DirectX::XM_PI)
			m_camOrbit -= DirectX::XM_2PI;
		if (m_camOrbit < -DirectX::XM_PI)
			m_camOrbit += DirectX::XM_2PI;
	}
	else {
		m_camOrbit += (0.f - m_camOrbit) * (1.f - pow(0.0001f, (float)dt));
	}

	// update mole rotation
	const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
	if (objects.size() > 0) {
		const std::shared_ptr<AnimationObject>& obj = objects[0];
		float4x4 orbitRotation = float4x4::CreateRotationY(m_camOrbit);
		obj->lookTo(float3::TransformNormal(float3(0, 0, 1), orbitRotation));
	}
}

void LobbyV2UIState::draw()
{
	// Draw background
	if (m_backgroundTexture.isLoaded()) {
		float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

		float x = (float)Graphics::getInstance()->getClientSize().x / 16;
		float y = (float)Graphics::getInstance()->getClientSize().y / 9;
		float2 fitBackgroundSize = (x > y ?
			float2(1.f, x / y) :
			float2(y / x, 1.f));

		float2 mousePos = float2((float)IO::get()->getMouseCoordinates().x, (float)IO::get()->getMouseCoordinates().y);
		float2 normMouseOffsetToCenter = float2(0.5f, 0.5f) - (mousePos / clientSize);

		const float backgroundPanningScale = 0.01f;
		const float2 backgroundSize = fitBackgroundSize * (1.f + backgroundPanningScale);
		const float2 backgroundOffset = normMouseOffsetToCenter * backgroundPanningScale;
		const float2 topLeftUV = float2(0.5f, 0.5f) - backgroundSize / 2 + backgroundOffset;
		const float2 bottomRightUV = float2(0.5f, 0.5f) + backgroundSize / 2 + backgroundOffset;

		Graphics::getInstance()->debugDraw_srvOnBackground(m_backgroundTexture.get().getSRV(), topLeftUV, bottomRightUV);
	}

	// Draw character overview
	m_sceneRoot.draw();

}

void LobbyV2UIState::drawUI()
{
	Graphics2D::BeginDraw();

	/*
	* Background needs to be drawn before the deferred rendering stage.
	* Using debugDraw_srvOnBackground.
	*/
	//CommonMenuFoundation::drawUI_background();

	// Stuff to draw
	m_backButton->render();

	m_UIRoot->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void LobbyV2UIState::play()
{
}

void LobbyV2UIState::pause()
{
}

void LobbyV2UIState::restart()
{
}
