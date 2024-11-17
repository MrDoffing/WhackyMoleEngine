#pragma once
class UITransform {
private:
	float2 m_translation = float2(0, 0);
	float2 m_scale = float2(1, 1);
	float m_rotation = 0;
	float2 m_skew = float2(0, 0);

	mutable bool m_isChanged_translation = false;
	mutable bool m_isChanged_scale = false;
	mutable bool m_isChanged_rotation = false;
	mutable bool m_isChanged_skew = false;
	mutable D2D1::Matrix3x2F m_mat_translation = D2D1::Matrix3x2F::Identity();
	mutable D2D1::Matrix3x2F m_mat_scale = D2D1::Matrix3x2F::Identity();
	mutable D2D1::Matrix3x2F m_mat_rotation = D2D1::Matrix3x2F::Identity();
	mutable D2D1::Matrix3x2F m_mat_skew = D2D1::Matrix3x2F::Identity();
	mutable bool m_isChanged_matrix = false;
	mutable D2D1::Matrix3x2F m_matrix = D2D1::Matrix3x2F::Identity();

public:

	void setTranslation(const float2& translation);
	void setTranslation(float x, float y);
	void setScale(const float2& scale);
	void setScale(float x, float y);
	void setScale(float xy);
	void setRotation(float rotation);
	void setSkew(const float2& skew);
	void setSkew(float angleX, float angleY);

	void move(const float2& movement);
	void rotate(float rotate);
	void scale(const float2& scaling);

	float2 getTranslation() const;
	float2 getScale() const;
	float getRotation() const;
	float2 getSkew() const;

	D2D1::Matrix3x2F getTranslationMatrix() const;
	D2D1::Matrix3x2F getScaleMatrix() const;
	D2D1::Matrix3x2F getRotationMatrix() const;
	D2D1::Matrix3x2F getSkewMatrix() const;
	D2D1::Matrix3x2F getMatrix() const;

	float2 transformPoint(const float2& point) const;
	float2 transformPointInverted(const float2& point) const;

};