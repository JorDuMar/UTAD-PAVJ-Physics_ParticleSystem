#pragma once

#include <GLCore.h>
#include <GLCoreUtils.h>

// Generic properties for all particles
struct ParticleProperties
{
	glm::vec2 vInitialPosition;
	glm::vec4 vColorBegin, vColorEnd;
	float fSizeBegin, fSizeEnd;
	glm::vec2 vSizeVariation;  //lerp
	float fLifeTime = 1.0f;

	glm::vec2 vInitialVelocity;
	glm::vec4 vVelocityVariation; //lerp
	bool bGravity;
	float fGravityScalar;
	float fDrag;

	bool bCollision;
	float fRestitution;
	glm::vec2 vCollisionNormal, vSurfacePoint;

	glm::vec2 vExternalForces = {0.f, 0.f};

};

class ParticleSystem
{
public:
	ParticleSystem();

	void OnUpdate(GLCore::Timestep _fTimeStep);
	void OnRender(GLCore::Utils::OrthographicCamera& _oCamera);

	void Emit(const ParticleProperties& _oParticleProps);
private:
	struct Particle
	{
		glm::vec2 vPosition;
		glm::vec2 vVelocity;
		float fSpin = 0.0f;

		float fLifeRemaining = 0.0f;
		ParticleProperties oParticleProps;

		bool bActive = false;
	};
	std::vector<Particle> m_tParticlePool;
	uint32_t m_uPoolIndex = 999;

	GLuint m_iQuadVA = 0;
	std::unique_ptr<GLCore::Utils::Shader> m_pParticleShader;
	GLint m_ParticleShaderViewProj, m_ParticleShaderTransform, m_ParticleShaderColor;
};