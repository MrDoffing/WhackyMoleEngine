#pragma once
#include "UIComponent.h"

#define PATH_IMAGES L"\\Assets\\UI\\Images\\"

/*
The SVG loader is similar to the Image/bitmap loader in that it loads in a spesific type of format, but in this case we load in vectors! 
This is important as we have quite a few icons that needs to be used in the program and we can't accept all of them being pixalated.
(or at least I can't - steph)
*/

class SVGLoader : public UIComponent {
private:
	Microsoft::WRL::ComPtr<IWICImagingFactory> m_bitMapFactory;
	Microsoft::WRL::ComPtr<IWICStream> m_stream;
	std::wstring m_file;
	float m_opacity = 1.f;

	Microsoft::WRL::ComPtr<ID2D1SvgElement> m_SvgRoot;
	Microsoft::WRL::ComPtr<ID2D1SvgDocument> m_svgDocument;

	HRESULT createBitMapFactory();
	HRESULT createStream(std::wstring filePath);
	HRESULT createSVGdocument();
	std::wstring getSVGFilePath(std::wstring svgFile);
	void scale() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	SVGLoader(GridPosition position = GridPosition(), std::wstring imageFile = L"") noexcept;
	virtual ~SVGLoader() = default;
	void update() override;
	void setOpacity(float alpha);

	void load(std::wstring imageFile);

	std::wstring getFile();
};