#include "SandboxLayer.h"

using namespace GLCore;
using namespace GLCore::Utils;

SandboxLayer::SandboxLayer()
	: m_CameraController(16.0f / 9.0f)
{
}

SandboxLayer::~SandboxLayer()
{
}

void SandboxLayer::OnAttach()
{
	EnableGLDebugging();

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//@TODO: Init particle props here
	m_oParticleProps.vColorBegin = { 61 / 255.0f, 158 / 255.0f, 219 / 255.0f, 1.0f };
	m_oParticleProps.vColorEnd = { 197 / 255.0f, 219 / 255.0f, 233 / 255.0f, 1.0f };

	m_oParticleProps.fSizeBegin = .5f;
	m_oParticleProps.fSizeEnd = 0.f;
	m_oParticleProps.vSizeVariation = { 0.1f, 0.3f };
	m_oParticleProps.fLifeTime = 1.f;

	m_oParticleProps.vInitialVelocity = { 5.f, 0.f };
	m_oParticleProps.vVelocityVariation = { 0.f, 1.f, 0.f, 5.f };
	m_oParticleProps.bGravity = true;
	m_oParticleProps.fGravityScalar = -9.81f;
	m_oParticleProps.fDrag = 3.f;

	m_oParticleProps.bCollision = true;
	m_oParticleProps.fRestitution = 0.f;
	m_oParticleProps.vCollisionNormal = { 0.f, 0.f };
	m_oParticleProps.vSurfacePoint = { 0.f, 0.f };
	

}

void SandboxLayer::OnDetach()
{
	// Shutdown
}

void SandboxLayer::OnEvent(Event& event)
{
	// Events
	m_CameraController.OnEvent(event);

	if (event.GetEventType() == EventType::WindowResize)
	{
		WindowResizeEvent& e = (WindowResizeEvent&)event;
		glViewport(0, 0, e.GetWidth(), e.GetHeight());
	}
}

void SandboxLayer::OnUpdate(Timestep _fTimeStep)
{
	m_CameraController.OnUpdate(_fTimeStep);

	// Render

	glClearColor(0,0,0, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	//--- Get emitter position based on camera zoom ---
	float x, y = 0.f;
	auto width = GLCore::Application::Get().GetWindow().GetWidth();
	auto height = GLCore::Application::Get().GetWindow().GetHeight();

	auto bounds = m_CameraController.GetBounds();
	x = 0.5 * bounds.GetWidth() - bounds.GetWidth() * 0.5f;
	y = bounds.GetHeight() * 0.5f - 0.5f * bounds.GetHeight();
	//------------------------------------------------------

	//@TODO: Particle system calls
	m_oParticleProps.vInitialPosition.x = x;
	m_oParticleProps.vInitialPosition.y = y;
	m_oParticleProps.vExternalForces = glm::vec2(0.f, 0.f);
	for (int i = 0; i < m_tExternalForces.size(); i++)
	{
		m_oParticleProps.vExternalForces += m_tExternalForces[i] /** static_cast<float>(_fTimeStep)*/;
	}

	m_ParticleSystem.Emit(m_oParticleProps);
	m_ParticleSystem.OnUpdate(_fTimeStep);
	m_ParticleSystem.OnRender(m_CameraController.GetCamera());

}

void SandboxLayer::OnImGuiRender()
{
	// @TODO: Full ImGui editor menu
	ImGui::Begin("Settings");
	ImGui::ColorEdit4("Birth Color", glm::value_ptr(m_oParticleProps.vColorBegin));
	ImGui::ColorEdit4("Death Color", glm::value_ptr(m_oParticleProps.vColorEnd));
	ImGui::Separator();

	ImGui::DragFloat("Initial Size", &m_oParticleProps.fSizeBegin);
	ImGui::DragFloat("Final Size", &m_oParticleProps.fSizeEnd);
	ImGui::DragFloat2("Variation Size", &m_oParticleProps.vSizeVariation[0]);
	ImGui::DragFloat("Life Time", &m_oParticleProps.fLifeTime);
	ImGui::Separator();

	ImGui::DragFloat2("Initial Velocity", &m_oParticleProps.vInitialVelocity[0]);
	ImGui::DragFloat4("Velocity Variation", &m_oParticleProps.vVelocityVariation[0]);
	ImGui::Checkbox("Simulate gravity", &m_oParticleProps.bGravity);
	ImGui::DragFloat("Gravity Scalar", &m_oParticleProps.fGravityScalar);
	ImGui::DragFloat("Drag", &m_oParticleProps.fDrag);
	ImGui::Separator();

	ImGui::Checkbox("Simulate collision", &m_oParticleProps.bCollision);
	ImGui::DragFloat("Restitution", &m_oParticleProps.fRestitution);
	ImGui::DragFloat2("Collision Normal", &m_oParticleProps.vCollisionNormal[0]);
	ImGui::DragFloat2("Surface Point", &m_oParticleProps.vSurfacePoint[0]);
	ImGui::Separator();
	
	ImGui::Text("External Forces");
	if (ImGui::Button("+"))
	{
		m_tExternalForces.push_back(glm::vec2(0.f, 0.f));
	}
	ImGui::SameLine();
	if (ImGui::Button("-"))
	{
		if(m_tExternalForces.size() > 0) m_tExternalForces.pop_back();
	}

	std::string sEFLabel = "External Force ";
	for (int i = 0; i < m_tExternalForces.size(); i++)
	{
		std::string sAux = sEFLabel + std::to_string(i+1);
		ImGui::InputFloat2(sAux.c_str(), &m_tExternalForces[i][0]);
	}

	ImGui::End();
}
