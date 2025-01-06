#include "pch.h"
#include "LobbyV2UIState.h"
#include "Network.h"
#include "GamePadHandler.h"
#include "UITextFormats.h"
#include "IOHandler.h"
#include "_ShapeLib.h"
#include "AnimationObject.h"

std::vector<float2> LobbyV2UIState::roundify(const std::vector<float2>& points, float radius, size_t quality)
{
	quality = max(quality, 3); // dont go below 3

	std::vector<float2> roundedPoints;
	for (int i = 1; i <= (int)points.size(); i++)
	{
		float2 pPre = points[(i - 1) % points.size()];
		float2 pCur = points[(i + 0) % points.size()];
		float2 pNex = points[(i + 1) % points.size()];
		float2 toPre = (pPre - pCur) / (pPre - pCur).Length();
		float2 toNex = (pNex - pCur) / (pNex - pCur).Length();
		float radians = DirectX::XM_PI - acos(toPre.Dot(toNex));

		float t1 = radius * (toPre.y + toNex.y) / (toPre.x - toNex.x);
		float t2 = -radius * (toPre.x + toNex.x) / (toPre.y - toNex.y);
		float t = abs(t1 > t2 ? t1 : t2);

		float2 pBegin = pCur + toPre * t;
		float2 pEnd = pCur + toNex * t;
		float2 pCircle = pBegin + float2(toPre.y, -toPre.x) * radius;

		for (size_t i = 0; i < quality; i++)
		{
			float v = ((float)i / (quality - 1)) * radians;
			float2 d = (pBegin - pCircle) / (pBegin - pCircle).Length();
			d = float2(d.x * cos(v) - d.y * sin(v), d.x * sin(v) + d.y * cos(v)); // rotate
			roundedPoints.push_back(pCircle + d * radius);
		}
	}

	return roundedPoints;
}

LobbyV2UIState::LobbyV2UIState() : StateItem("LobbyV2UIState")
{
	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_backgroundTexture = TextureRepository::getInstance()->get("mine.png", false);

	m_sceneRoot.load_rootScene("CharacterOverview");

	m_UIRoot = std::make_shared<UIGroup>();

	// Back Button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), UITextFormats::GetFormat(UITextFormats::Button), L"BACK", 10.0f);
	m_UIRoot->addChild(m_backButton);

	// Used to create new local scope parents
	auto fNewParentScope = [](std::shared_ptr<UIGroup>& previousParent) -> std::shared_ptr<UIGroup> {
		std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
		previousParent->addChild(group);
		return group;
		};

	// Color Picker
	{
		std::shared_ptr<UIGroup> parent = std::make_shared<UIGroup>();
		m_UIRoot->addChild(parent);
		parent->setTranslation(float2(screenSize.x, 0) + float2(-129.f - 60.f, 129.f + 60.f));
		{ // Bounding Area
			float radius = 300.f;
			float2 pos(0, 0);
			float2 size(radius * 2, radius * 2);
			std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
			parent->addChild(node);
			node->setSolidFillColor(UIPalette::Transparent);
			//node->setSolidFillColor(Color(float3(1.f), 0.25f)); // DEBUG
			m_colorPickerBoundingArea = node;
		}
		// minerals
		{
			for (size_t i = 0; i < (int)ShapeLib_Mineral::ColorType::LENGTH; i++)
			{
				ColorPickerShard shard;

				float angle = (float)i / (float)ShapeLib_Mineral::ColorType::LENGTH * DirectX::XM_2PI;
				angle -= DirectX::XM_PIDIV2; // start at top, goes clockwise
				constexpr float partScale = 60.f;
				constexpr float radiusOffset = partScale + 15.f + 54.f;
				// group
				std::shared_ptr<UIGroup> parent2 = fNewParentScope(parent);
				parent2->setTranslation(float2(cos(angle), sin(angle)) * radiusOffset);
				parent2->setRotation(RadianToDegree(angle + DirectX::XM_PIDIV2));
				// bounding box
				{
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					parent2->addChild(node);
					node->createShape(ShapeLib_Mineral::scaleShape(ShapeLib_Mineral::partFull, partScale));
					node->setSolidFillColor(UIPalette::Transparent);
					shard.boundingBox = node; // use for intersection tests
				}
				{ // shard visual
					// container
					std::shared_ptr<UIGroup> parent3 = fNewParentScope(parent2);
					shard.group = parent3;
					// parts
					{ // Top
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						parent3->addChild(node);
						node->createShape(ShapeLib_Mineral::scaleShape(ShapeLib_Mineral::partFull, partScale));
						node->setSolidFillColor(ShapeLib_Mineral::getPartColor(ShapeLib_Mineral::ColorType(i), ShapeLib_Mineral::PartType::Top));
					}
					{ // Right
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						parent3->addChild(node);
						node->createShape(ShapeLib_Mineral::scaleShape(ShapeLib_Mineral::partRight, partScale));
						node->setSolidFillColor(ShapeLib_Mineral::getPartColor(ShapeLib_Mineral::ColorType(i), ShapeLib_Mineral::PartType::Right));
					}
					{ // Left
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						parent3->addChild(node);
						node->createShape(ShapeLib_Mineral::scaleShape(ShapeLib_Mineral::partLeft, partScale));
						node->setSolidFillColor(ShapeLib_Mineral::getPartColor(ShapeLib_Mineral::ColorType(i), ShapeLib_Mineral::PartType::Left));
					}
					bool isSelected = (m_colorPicker_selected == i);
					{ // Outline
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						parent3->addChild(node);
						node->createShape(ShapeLib_Mineral::scaleShape(ShapeLib_Mineral::partFull, partScale));
						node->setSolidFillColor(UIPalette::Transparent);
						node->setSolidOutline(UIPalette::White, 5.f);
						node->setVisibility(isSelected);
						shard.outlineOuter = node;
					}
					{ // Outline
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						parent3->addChild(node);
						node->createShape(ShapeLib_Mineral::scaleShape(ShapeLib_Mineral::partFull, partScale));
						node->setSolidFillColor(UIPalette::Transparent);
						node->setSolidOutline(UIPalette::Black, 2.f);
						node->setVisibility(isSelected);
						shard.outlineInner = node;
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
			float buttonIndent = 20.f;
			float shadowOffset = 6.f;
			{ // LB button
				float2 buttonSize(54.f, 35.f);
				std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
				buttonGroup->setTranslation(-612.f / 2 + buttonSize.x / 2, -shadowOffset / 2);
				{ // background
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setSolidFillColor(Color(0x625565, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2 - buttonIndent, -buttonSize.y / 2),
						float2(buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // text
					float2 pos(0, 0);
					float2 size = buttonSize;
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(pos, size, HorAlign::Center, VerAlign::Center),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"LB");
					buttonGroup->addChild(node);
					node->setColor(UIPalette::White);
				}
			}
			{ // Settings button
				float2 buttonSize(131.f, 35.f);
				std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
				buttonGroup->setTranslation(-612.f / 2 + 54.f + buttonSize.x / 2, 0);
				{ // background shadow
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setSolidFillColor(Color(0x2b3c75, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // background
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setSolidFillColor(Color(0x2d71b7, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // text
					float2 pos(0, 0);
					float2 size = buttonSize;
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(pos, size, HorAlign::Center, VerAlign::Center),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"SETTINGS");
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setColor(UIPalette::White);
				}
			}
			{ // Damage button
				float2 buttonSize(123.f, 35.f);
				std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
				buttonGroup->setTranslation(-612.f / 2 + 54.f + 131.f + buttonSize.x / 2, 0);
				{ // background shadow
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setSolidFillColor(Color(0xfb6b1d, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // background
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setSolidFillColor(Color(0xf79617, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // text
					float2 pos(0, 0);
					float2 size = buttonSize;
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(pos, size, HorAlign::Center, VerAlign::Center),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"DAMAGE");
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setColor(UIPalette::White);
				}
			}
			{ // Movement button
				float2 buttonSize(157.f, 35.f);
				std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
				buttonGroup->setTranslation(-612.f / 2 + 54.f + 131.f + 123.f + buttonSize.x / 2, 0);
				{ // background shadow
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setSolidFillColor(Color(0xfb6b1d, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2 - buttonIndent, -buttonSize.y / 2),
						float2(buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // background
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setSolidFillColor(Color(0xf79617, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2 - buttonIndent, -buttonSize.y / 2),
						float2(buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // text
					float2 pos(0, 0);
					float2 size = buttonSize;
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(pos, size, HorAlign::Center, VerAlign::Center),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"MOVEMENT");
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setColor(UIPalette::White);
				}
			}
			{ // Melee button
				float2 buttonSize(93.f, 35.f);
				std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
				buttonGroup->setTranslation(-612.f / 2 + 54.f + 131.f + 123.f + 157.f + buttonSize.x / 2, 0);
				{ // background shadow
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setSolidFillColor(Color(0xfb6b1d, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // background
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setSolidFillColor(Color(0xf79617, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // text
					float2 pos(0, 0);
					float2 size = buttonSize;
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(pos, size, HorAlign::Center, VerAlign::Center),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"MELEE");
					buttonGroup->addChild(node);
					node->setTranslation(0, -shadowOffset);
					node->setColor(UIPalette::White);
				}
			}
			{ // RB button
				float2 buttonSize(54.f, 35.f);
				std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
				buttonGroup->setTranslation(-612.f / 2 + 54.f + 131.f + 123.f + 157.f + 93.f + buttonSize.x / 2, -shadowOffset / 2);
				{ // background
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					buttonGroup->addChild(node);
					node->setSolidFillColor(Color(0x625565, 1.f));
					node->createShape(roundify({
						float2(buttonSize.x / 2, -buttonSize.y / 2),
						float2(buttonSize.x / 2 - buttonIndent, buttonSize.y / 2),
						float2(-buttonSize.x / 2, buttonSize.y / 2),
						float2(-buttonSize.x / 2 + buttonIndent, -buttonSize.y / 2),
						}, 5.f, 8));
				}
				{ // text
					float2 pos(0, 0);
					float2 size = buttonSize;
					std::shared_ptr<Text> node = std::make_shared<Text>(
						GridPosition(pos, size, HorAlign::Center, VerAlign::Center),
						UITextFormats::CreateFormat(L"Gogono Cocoa Mochi", 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
						L"RB");
					buttonGroup->addChild(node);
					node->setColor(UIPalette::White);
				}
			}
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
				Color col = ShapeLib_Mineral::getPartColor(ShapeLib_Mineral::ColorType(m_colorPicker_selected), ShapeLib_Mineral::PartType::Right);
				obj->getAnimation().setColor(col.getRGB());
			}
		}
	}


	// color picker shards interaction
	bool isWithinColorPicker = m_colorPickerBoundingArea->checkMouseIntersection();
	// ### TEMPORARY ###
	if (isWithinColorPicker && IO::mousePressed(IO::RIGHT))
		m_colorPickerOpen = !m_colorPickerOpen;
	isWithinColorPicker = m_colorPickerOpen;
	// #################
	m_colorPickerAnim = Clamp<float>(m_colorPickerAnim + (float)dt * (isWithinColorPicker ? 1 : -1), 0, m_colorPickerAnimMax);
	for (int i = 0; i < m_colorPickerShards.size(); i++)
	{
		ColorPickerShard& shard = m_colorPickerShards[i];
		bool isSelected = (i == m_colorPicker_selected);
		bool isHovered = shard.boundingBox->checkMouseIntersection();

		// movement
		bool shardActive = (m_colorPickerAnim > (0.5f + i) * (m_colorPickerAnimMax / m_colorPickerShards.size()));
		float desiredPos = (shardActive ? (isHovered ? -10 : 0) : 30.f + 15.f + 54.f);
		shard.vel += (desiredPos - shard.pos) * (float)dt * 150.f;
		shard.pos += shard.vel * (float)dt;
		shard.vel += (0 - shard.vel) * (1.f - pow(0.00001f, dt)); // decrease velocity
		shard.group->setTranslation(shard.group->getTranslation().x, shard.pos);
		shard.group->setVisibility(shard.pos < 30.f + 15.f + 54.f);
		// selection
		if (isHovered && IO::mousePressed(IO::LEFT)) {
			if (m_colorPicker_selected != -1) {
				m_colorPickerShards[m_colorPicker_selected].outlineOuter->setVisibility(false); // hide previous
				m_colorPickerShards[m_colorPicker_selected].outlineInner->setVisibility(false);
			}
			m_colorPicker_selected = (isSelected ? m_colorPicker_selected : i);
			m_colorPickerShards[m_colorPicker_selected].outlineOuter->setVisibility(true); // show new
			m_colorPickerShards[m_colorPicker_selected].outlineInner->setVisibility(true);

			// update mole color
			const std::vector<std::shared_ptr<AnimationObject>>& objects = *m_sceneRoot.getGameObjects<AnimationObject>();
			if (objects.size() > 0) {
				const std::shared_ptr<AnimationObject>& obj = objects[0];
				if (obj->getAnimation().isLoaded()) {
					Color col = ShapeLib_Mineral::getPartColor(ShapeLib_Mineral::ColorType(m_colorPicker_selected), ShapeLib_Mineral::PartType::Right);
					obj->getAnimation().setColor(col.getRGB());
				}
			}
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

	// Setup perspective
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	const float3 cameraPos = float3(-0.204f, 0.299f, 0.768f);
	const Quaternion cameraRot = Quaternion(0.021f, 0.930f, -0.053f, 0.364f);
	camera.setPosition(cameraPos);
	camera.setRotation(cameraRot);
	camera.projectionProperties().m_fieldOfView = DegreeToRadian(60.f);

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
