#pragma once
#include "UIComponent.h"

#define PATH_IMAGES L"\\Assets\\UI\\Images\\"

/*
The SVG loader is similar to the Image/bitmap loader in that it loads in a spesific type of format, but in this case we load in vectors! 
This is important as we have quite a few icons that needs to be used in the program and we can't accept all of them being pixalated
(or at least I can't - steph)
*/

class SVGLoader : public UIComponent {
private:
	Microsoft::WRL::ComPtr<ID2D1SvgDocument> m_svgDocument;

	void loadSVG(std::wstring svgFile);
	std::wstring getSVGFilePath(std::wstring svgFile);
	void scale() override;
	void update() override;
public:
	SVGLoader(GridPosition position = GridPosition(), std::wstring imageFile = L"Bomb.svg") noexcept;
	virtual ~SVGLoader() = default;

	void render() override;
};