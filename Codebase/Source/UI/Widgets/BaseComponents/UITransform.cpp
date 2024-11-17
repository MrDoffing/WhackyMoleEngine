#include "pch.h"
#include "UITransform.h"

void UITransform::setTranslation(const float2& translation)
{
	if (m_translation != translation) {
		m_translation = translation;
		m_isChanged_translation = true;
		m_isChanged_matrix = true;
	}
}

void UITransform::setTranslation(float x, float y)
{
	setTranslation(float2(x, y));
}

void UITransform::setScale(const float2& scale)
{
	if (m_scale != scale) {
		m_scale = scale;
		m_isChanged_scale = true;
		m_isChanged_matrix = true;
	}
}

void UITransform::setScale(float x, float y)
{
	setScale(float2(x, y));
}

void UITransform::setScale(float xy)
{
	setScale(xy, xy);
}

void UITransform::setRotation(float rotation)
{
	if (m_rotation != rotation) {
		m_rotation = rotation;
		m_isChanged_rotation = true;
		m_isChanged_matrix = true;
	}
}

void UITransform::setSkew(const float2& skew)
{
	if (m_skew != skew) {
		m_skew = skew;
		m_isChanged_skew = true;
		m_isChanged_matrix = true;
	}
}

void UITransform::setSkew(float angleX, float angleY)
{
	setSkew(float2(angleX, angleY));
}

void UITransform::move(const float2& movement)
{
	setTranslation(getTranslation() + movement);
}

void UITransform::rotate(float rotate)
{
	setRotation(getRotation() + rotate);
}

void UITransform::scale(const float2& scaling)
{
	setScale(getScale() * scaling);
}

float2 UITransform::getTranslation() const
{
	return m_translation;
}

float2 UITransform::getScale() const
{
	return m_scale;
}

float UITransform::getRotation() const
{
	return m_rotation;
}

float2 UITransform::getSkew() const
{
	return m_skew;
}

D2D1::Matrix3x2F UITransform::getTranslationMatrix() const
{
	if (m_isChanged_translation) {
		m_isChanged_translation = false;
		m_mat_translation = D2D1::Matrix3x2F::Translation(m_translation.x, m_translation.y);
	}
	return m_mat_translation;
}

D2D1::Matrix3x2F UITransform::getScaleMatrix() const
{
	if (m_isChanged_scale) {
		m_isChanged_scale = false;
		m_mat_scale = D2D1::Matrix3x2F::Scale(m_scale.x, m_scale.y);
	}
	return m_mat_scale;
}

D2D1::Matrix3x2F UITransform::getRotationMatrix() const
{
	if (m_isChanged_rotation) {
		m_isChanged_rotation = false;
		m_mat_rotation = D2D1::Matrix3x2F::Rotation(m_rotation);
	}
	return m_mat_rotation;
}

D2D1::Matrix3x2F UITransform::getSkewMatrix() const
{
	if (m_isChanged_skew) {
		m_isChanged_skew = false;
		m_mat_skew = D2D1::Matrix3x2F::Skew(m_skew.x, m_skew.y);
	}
	return m_mat_skew;
}

D2D1::Matrix3x2F UITransform::getMatrix() const
{
	if (m_isChanged_matrix) {
		m_isChanged_matrix = false;
		m_matrix = getSkewMatrix() * getScaleMatrix() * getRotationMatrix() * getTranslationMatrix();
	}
	return m_matrix;
}

float2 UITransform::transformPoint(const float2& point) const
{
	D2D1_POINT_2F tmpP = D2D1::Point2F(point.x, point.y);
	tmpP = getMatrix().TransformPoint(tmpP);
	return float2(tmpP.x, tmpP.y);
}

float2 UITransform::transformPointInverted(const float2& point) const
{
	D2D1_POINT_2F tmpP = D2D1::Point2F(point.x, point.y);
	D2D1::Matrix3x2F mat = getMatrix();
	mat.Invert();
	tmpP = mat.TransformPoint(tmpP);
	return float2(tmpP.x, tmpP.y);
}
