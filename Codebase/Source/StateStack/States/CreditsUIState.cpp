#include "pch.h"
#include "CreditsUIState.h"
#include "Localization.h"

CreditsUIState::CreditsUIState() : StateItem("CreditsUIState")
{
}

void CreditsUIState::init()
{
    // Create text formats
    std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 48.0f);
    titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

    std::shared_ptr<TextFormat> categoryFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 28.0f);
    categoryFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

    std::shared_ptr<TextFormat> creditsFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
    creditsFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

    std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);

    // Get screen dimensions for centering
    DirectX::XMINT2 screenSize = Graphics::getInstance()->getClientSize();
    float screenWidth = static_cast<float>(screenSize.x);
    float screenHeight = static_cast<float>(screenSize.y);

    // Layout constants
    const float y = 50.0f;
    const float headerHeight = 40.0f;
    const float spacingHeader = 60.0f;
    const float HeaderSpacing = 5.0f;
    const float contentHeightDevelopers = 170.0f;
    const float contentHeight = 50.0f;
    const float spacingSection = 70.0f;
    const float baseGap = 20.0f;
    const float perLineGap = 8.0f;
    const float spacingAfterHeader = 30.0f;

    // Calculate number of lines for dynamic spacing
    auto countLines = [](const std::wstring& text) {
        return static_cast<int>(std::count(text.begin(), text.end(), L'\n')) + 1;
    };

    // Title
    m_title = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, y), float2(400.0f, 50.0f), HorAlign::Center, VerAlign::Top), titleFormat, Localization::getWString(L"ui.credits.title"));
    m_title->setColor(UIPalette::CarrotOrange);

    // Developers section
    float currentY = y + spacingHeader + 10.0f;
    m_developersHeader = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, headerHeight), HorAlign::Center, VerAlign::Top), categoryFormat, Localization::getWString(L"ui.credits.developers"));
    m_developersHeader->setColor(UIPalette::CarrotOrange);
    
    currentY += spacingAfterHeader;
    std::wstring developersText = L"Adrian Tegelind\n"
                                 L"Elin H\u00E4gg\n"
                                 L"Filip Unger\n"
                                 L"Linus \u00D6stergaard\n"
                                 L"Nathanael Remstedt\n"
                                 L"Simon Andreasson\n"
                                 L"Stephanie Sundqvist Tepfers";
    m_developersText = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, contentHeightDevelopers), HorAlign::Center, VerAlign::Top), creditsFormat, developersText);
 
    // Calculate gap after developers section
    float afterDevelopersGap = baseGap + (countLines(developersText) - 1) * perLineGap;
    currentY += contentHeightDevelopers + afterDevelopersGap;

    // Audio section
    m_audioHeader = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, headerHeight), HorAlign::Center, VerAlign::Top), categoryFormat, Localization::getWString(L"ui.credits.audio"));
    m_audioHeader->setColor(UIPalette::CarrotOrange);
    
    currentY += spacingAfterHeader;
    std::wstring audioText = L"David Lindahl";
    m_audioText = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, contentHeight), HorAlign::Center, VerAlign::Top), creditsFormat, audioText);
    currentY += contentHeight + baseGap + (countLines(audioText) - 1) * perLineGap;

    // Music section
    m_musicHeader = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, headerHeight), HorAlign::Center, VerAlign::Top), categoryFormat, Localization::getWString(L"ui.credits.music"));
    m_musicHeader->setColor(UIPalette::CarrotOrange);
    
    currentY += spacingAfterHeader;
    std::wstring musicText = L"Felicia Lindahl\n"
                            L"William Birkegaard Horslund";
    m_musicText = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, contentHeight), HorAlign::Center, VerAlign::Top), creditsFormat, musicText);
    currentY += contentHeight + spacingSection;

    // Marketing section
    m_marketingHeader = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, headerHeight), HorAlign::Center, VerAlign::Top), categoryFormat, Localization::getWString(L"ui.credits.marketing"));
    m_marketingHeader->setColor(UIPalette::CarrotOrange);
    
    currentY += spacingAfterHeader;
    std::wstring marketingText = L"F*MAD\n"
                                 L"Lukas Frejid";
    m_marketingText = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, contentHeight), HorAlign::Center, VerAlign::Top), creditsFormat, marketingText);
    currentY += contentHeight + spacingSection;

    // Special Thanks section
    m_thanksHeader = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, headerHeight), HorAlign::Center, VerAlign::Top), categoryFormat, Localization::getWString(L"ui.credits.special_thanks"));
    m_thanksHeader->setColor(UIPalette::CarrotOrange);
    
    currentY += spacingAfterHeader;
    std::wstring thanksText = L"Albin Liljegren";
    m_thanksText = std::make_shared<Text>(GridPosition(float2(screenWidth * 0.5f, currentY), float2(400.0f, contentHeight), HorAlign::Center, VerAlign::Top), creditsFormat, thanksText);

    // Back button positioned in bottom left
    m_backButton = std::make_shared<Button>(GridPosition(20.0f, screenHeight - 65.0f, 220.0f, screenHeight - 20.0f), buttonFormat, Localization::getWString(L"ui.common.back"), 10.0f);
}

void CreditsUIState::destruct()
{
    m_title.reset();
    m_developersHeader.reset();
    m_developersText.reset();
    m_audioHeader.reset();
    m_audioText.reset();
    m_musicHeader.reset();
    m_musicText.reset();
    m_marketingHeader.reset();
    m_marketingText.reset();
    m_thanksHeader.reset();
    m_thanksText.reset();
    m_backButton.reset();
}

void CreditsUIState::update(float dt)
{
    CommonMenuFoundation::update(dt);

    if (Controls::controlDown(Controls::BACK))
        m_backButton->setGamepadDown(true);
    if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK))
    {
        m_backButton->setGamepadDown(false);
        StateItem::pop_one(false);
    }
}

void CreditsUIState::draw()
{
}

void CreditsUIState::drawUI()
{
    Graphics2D::BeginDraw();

    CommonMenuFoundation::drawUI_background();

    m_title->render();
    m_developersHeader->render();
    m_developersText->render();
    m_audioHeader->render();
    m_audioText->render();
    m_musicHeader->render();
    m_musicText->render();
    m_marketingHeader->render();
    m_marketingText->render();
    m_thanksHeader->render();
    m_thanksText->render();
    m_backButton->render();

    CommonMenuFoundation::drawUI_cursor();

    Graphics2D::EndDraw();
}

void CreditsUIState::play()
{
}

void CreditsUIState::pause()
{
}

void CreditsUIState::restart()
{
}
