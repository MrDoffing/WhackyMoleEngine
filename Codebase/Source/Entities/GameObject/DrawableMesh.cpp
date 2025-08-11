#include "pch.h"
#include "DrawableMesh.h"
#include "Graphics.h"

void DrawableMesh::_draw(const float4x4& matrix)
{
	if (m_meshResource.isLoaded())
	{
		bool updateMatrix = false;

		if (m_renderingSpace & RenderingSpace::WorldSpace && m_fbxName != "") {
			Graphics::getInstance()->debugDraw_model(m_fbxName, matrix, getColor());
		}
		else if (m_renderingSpace & RenderingSpace::WorldSpace) {
			m_cbuffer_color.init(); // create color buffer if null
			updateMatrix = true;

			m_meshResource.get().fillPipelineInstance(*m_instance.get());

			m_instance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
			m_instance->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
			Graphics::getInstance()->pushPipelineInstance(m_instance, RenderingSection::OpaqueRendering);
		}
		else if (m_renderingSpace & RenderingSpace::ViewSpace)
		{
			m_cbuffer_color.init(); // create color buffer if null
			updateMatrix = true;

			m_meshResource.get().fillPipelineInstance(*m_instance_view.get());

			m_instance_view->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
			m_instance_view->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
			Graphics::getInstance()->pushPipelineInstance(m_instance_view, RenderingSection::ViewspaceRendering);
		}
		if (m_renderingSpace & RenderingSpace::ScanningSpace) {
			updateMatrix = true;
			m_meshResource.get().fillPipelineInstance(*m_instance_scanning.get());
			m_instance_scanning->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
			Graphics::getInstance()->pushPipelineInstance(m_instance_scanning, RenderingSection::LateRendering);
		}
		if (m_renderOutline)
		{
			updateMatrix = true;
			m_request->fillPipelineInstances_mesh(DrawableObject::getMatrixBuffer());
			Graphics::getInstance()->pushOutlineRequest(m_request);
		}
		if (updateMatrix)
			DrawableObject::updateMatrixBuffer(matrix);
	}
}

DirectX::BoundingBox DrawableMesh::getLocalBoundingBox() const
{
	if (m_meshResource.isLoaded())
		return m_meshResource.get().getLocalBoundingBox();
	else
	{
		DirectX::BoundingBox bb;
		DirectX::BoundingBox::CreateFromPoints(bb, getPosition(), getPosition()); // Point with no extensions
		return bb;
	}
}

void DrawableMesh::setColor(Color color)
{
	m_cbuffer_color.set(color.getRGBA());
	m_cbuffer_color.updateBuffer();
}

void DrawableMesh::setColorRGB(Color color)
{
	color.m_opacity = m_cbuffer_color.w;
	m_cbuffer_color.set(color.getRGBA());
	m_cbuffer_color.updateBuffer();
}

void DrawableMesh::setColorAlpha(float alpha)
{
	m_cbuffer_color.w = alpha;
	m_cbuffer_color.updateBuffer();
}

Color DrawableMesh::getColor() const
{
	return Color(m_cbuffer_color);
}

Mesh* DrawableMesh::getMesh() const
{
	if (m_meshResource.isLoaded())
		return &m_meshResource.get();
	return nullptr;
}

std::string DrawableMesh::getMeshName() const
{
	return m_fbxName;
}

//void DrawableMesh::setMesh(std::shared_ptr<Mesh> mesh)
//{
//	m_mesh = mesh;
//	m_fbxName = "";
//	m_request->setMesh(m_mesh); // outline
//}

void DrawableMesh::setRenderingSpace(UINT space)
{
	m_renderingSpace = space;
}

std::shared_ptr<OutlineRequest> DrawableMesh::getOutline()
{
	return m_request;
}

void DrawableMesh::renderOutline(bool state)
{
	m_renderOutline = state;
}

bool DrawableMesh::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (m_meshResource.isLoaded())
	{
		if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
			return false;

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
		if (m_meshResource.get().raycast(lrayPos, lrayDir, lrayDistance, lIntersectionPosition, lIntersectionNormal))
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

bool DrawableMesh::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float4x4 parentMatrix)
{
	if (m_meshResource.isLoaded())
	{
		if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
			return false;

		// Get matrices
		float4x4 mWorld = getMatrix() * parentMatrix;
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
		if (m_meshResource.get().raycast(lrayPos, lrayDir, lrayDistance, lIntersectionPosition, lIntersectionNormal))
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
	m_fbxName = fbxName;
	m_meshResource = MeshRepository::getInstance()->get(fbxName, true);
	m_request->setMesh(m_meshResource);

	return true;
}

DrawableMesh::DrawableMesh()
{
	m_cbuffer_color.set(float4(1.f));
}
