#include "pch.h"
#include "DrawableMesh.h"
#include "Graphics.h"
#include "MeshRepository.h"

void DrawableMesh::_draw(const float4x4& matrix)
{
	if (m_fbxName != "")
		Graphics::getInstance()->debugDraw_model(m_fbxName, matrix, m_color);
}

DirectX::BoundingBox DrawableMesh::getLocalBoundingBox() const
{
	if (m_mesh.get())
		return m_mesh->getLocalBoundingBox();
	else
	{
		DirectX::BoundingBox bb;
		DirectX::BoundingBox::CreateFromPoints(bb, getPosition(), getPosition()); // Point with no extensions
		return bb;
	}
}

void DrawableMesh::setColor(float3 color)
{
	m_color = color;
}

float3 DrawableMesh::getColor() const
{
	return m_color;
}

std::shared_ptr<Mesh> DrawableMesh::getMesh() const
{
	return m_mesh;
}

std::string DrawableMesh::getMeshName() const
{
	return m_fbxName;
}

bool DrawableMesh::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (m_mesh.get())
	{
		// Get matrices
		float4x4 mWorld = getMatrix();
		float4x4 mInvWorld = mWorld.Invert();
		float4x4 mInvTraWorld = mInvWorld.Transpose();
		// Transform to local space
		float3 lrayPos = float3::Transform(rayPosition, mInvWorld);
		float3 lrayPosDest = float3::Transform(rayPosition + rayDirection * distance, mInvWorld);
		float3 lrayDir = lrayPosDest - lrayPos;
		float lrayDistance = lrayDir.Length();
		lrayDir /= lrayDistance;
		// local raycast
		float3 lIntersectionPosition, lIntersectionNormal;
		if (m_mesh->raycast(lrayPos, lrayDir, lrayDistance, lIntersectionPosition, lIntersectionNormal))
		{
			// position
			intersectionPosition = float3::Transform(lIntersectionPosition, mWorld);
			// normal
			intersectionNormal = float3::TransformNormal(lIntersectionNormal, mInvTraWorld);
			intersectionNormal.Normalize();
			// distance
			distance = (intersectionPosition - rayPosition).Length();
			return true; // hit
		}
		else
			return false; // miss
	}
	return false; // no mesh
}

bool DrawableMesh::load(std::string fbxName)
{
	std::shared_ptr<MeshResource> meshResource = MeshRepository::getInstance()->get(fbxName);
	if (meshResource.get() == nullptr)
		return false;
	m_mesh = meshResource->mesh;
	m_fbxName = fbxName;
	return true;
}

DrawableMesh::DrawableMesh()
{
}
