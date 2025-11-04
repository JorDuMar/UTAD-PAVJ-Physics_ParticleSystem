#include "ParticleSystem.h"

#include "Random.h"

#include <glm/gtc/constants.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/compatibility.hpp>

ParticleSystem::ParticleSystem()
{
	m_tParticlePool.resize(1000);
}

void ParticleSystem::OnUpdate(GLCore::Timestep _fTimeStep)
{
	for (Particle& oParticle : m_tParticlePool)
	{
		if (!oParticle.bActive)
		{
			continue;
		}

		//@TODO: Physics simulation

		

		//FORCES
		//Gravity
		float velGravity = oParticle.vVelocity.y + oParticle.oParticleProps.fGravityScalar * static_cast<float>(_fTimeStep);
		oParticle.vVelocity.y = oParticle.oParticleProps.bGravity ? velGravity : oParticle.vVelocity.y;
		oParticle.vVelocity -= oParticle.vVelocity * oParticle.oParticleProps.fDrag * static_cast<float>(_fTimeStep);
		oParticle.vVelocity += oParticle.oParticleProps.vExternalForces * static_cast<float>(_fTimeStep);
		// v.y = bSimGravity? Vg : Vy (vg = vy + gravityScalar * time)
		//-V * factorDrag * time
		//Fuerza externas = añadir a la velocidad (y deltatime)
		
		glm::vec2 vCollisionNormal = glm::normalize(oParticle.oParticleProps.vCollisionNormal);
		float fDotDirCollision = glm::dot(oParticle.vVelocity, vCollisionNormal);
		glm::vec2 vParticleSurface = oParticle.vPosition - oParticle.oParticleProps.vSurfacePoint;
		float fDotThroughCollision = glm::dot(vCollisionNormal, vParticleSurface);

		glm::vec2 vNewVelocity = (-2.f * fDotDirCollision * vCollisionNormal + oParticle.vVelocity) * oParticle.oParticleProps.fRestitution;
		bool bCollisionBoing = oParticle.oParticleProps.bCollision && fDotDirCollision < 0.f && fDotThroughCollision < 0.f;

		oParticle.vVelocity = bCollisionBoing ? vNewVelocity : oParticle.vVelocity;
		//Colisiones
		//1.Detectar dirección particula (vel normal) y normal superficie enfrentadas (dot produt, glm) ->Importa el coseno (solo colisiones con vectores enfrentados, coseno menor que 0)
		//2.Vector entre punto de plano y particula->Calculamos dot entre normal colision.Signo cambia si ha atravesado plano o no (si atraviesa es negativo)
		//3.Operador ternario, si colision nueva velocidad(factor restitucion)
		//Cálculo velocidad rebote. V1 = V0 - 2 *fDot * n(normalizado) --> V0 * n(norm) = Modulo V0 * coseno
		// fDot = glm::dot(v0, n(norm))
		
			
		//Posicion --> Pos + vel * time
		oParticle.vPosition += oParticle.vVelocity * static_cast<float>(_fTimeStep);

		oParticle.fSpin += 0.01f * _fTimeStep;
		oParticle.fLifeRemaining -= static_cast<float>(_fTimeStep);
		oParticle.bActive = oParticle.fLifeRemaining < 0.f ? false : true;
	}
}

void ParticleSystem::OnRender(GLCore::Utils::OrthographicCamera& _oCamera)
{
	if (!m_iQuadVA)
	{
		float vertices[] = {
			 -0.5f, -0.5f, 0.0f,
			  0.5f, -0.5f, 0.0f,
			  0.5f,  0.5f, 0.0f,
			 -0.5f,  0.5f, 0.0f
		};

		glCreateVertexArrays(1, &m_iQuadVA);
		glBindVertexArray(m_iQuadVA);

		GLuint quadVB, quadIB;
		glCreateBuffers(1, &quadVB);
		glBindBuffer(GL_ARRAY_BUFFER, quadVB);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

		glEnableVertexArrayAttrib(quadVB, 0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), 0);

		uint32_t indices[] = {
			0, 1, 2, 2, 3, 0
		};

		glCreateBuffers(1, &quadIB);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIB);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		m_pParticleShader = std::unique_ptr<GLCore::Utils::Shader>(GLCore::Utils::Shader::FromGLSLTextFiles("assets/shader.glsl.vert", "assets/shader.glsl.frag"));
		m_ParticleShaderViewProj = glGetUniformLocation(m_pParticleShader->GetRendererID(), "u_ViewProj");
		m_ParticleShaderTransform = glGetUniformLocation(m_pParticleShader->GetRendererID(), "u_Transform");
		m_ParticleShaderColor = glGetUniformLocation(m_pParticleShader->GetRendererID(), "u_Color");
	}

	glUseProgram(m_pParticleShader->GetRendererID());
	glUniformMatrix4fv(m_ParticleShaderViewProj, 1, GL_FALSE, glm::value_ptr(_oCamera.GetViewProjectionMatrix()));

	for (auto& particle : m_tParticlePool)
	{
		if (!particle.bActive)
			continue;

		// Fade away particles
		float life = particle.fLifeRemaining / particle.oParticleProps.fLifeTime;
		glm::vec4 color = glm::lerp(particle.oParticleProps.vColorEnd, particle.oParticleProps.vColorBegin, life);

		float size = glm::lerp(particle.oParticleProps.fSizeEnd, particle.oParticleProps.fSizeBegin, life);
		
		// Render
		glm::mat4 transform = glm::translate(glm::mat4(1.0f), { particle.vPosition.x, particle.vPosition.y, 0.0f })
			* glm::rotate(glm::mat4(1.0f), particle.fSpin, { 0.0f, 0.0f, 1.0f })
			* glm::scale(glm::mat4(1.0f), { size, size, 1.0f });
		glUniformMatrix4fv(m_ParticleShaderTransform, 1, GL_FALSE, glm::value_ptr(transform));
		glUniform4fv(m_ParticleShaderColor, 1, glm::value_ptr(color));
		glBindVertexArray(m_iQuadVA);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
	}
}

void ParticleSystem::Emit(const ParticleProperties& _oParticleProps)
{
	Particle& oParticle = m_tParticlePool[m_uPoolIndex];

	// @TODO: Initialize particle
	oParticle.oParticleProps = _oParticleProps;
	oParticle.vPosition = _oParticleProps.vInitialPosition;
	oParticle.vVelocity = _oParticleProps.vInitialVelocity;

	oParticle.vVelocity.x += glm::lerp(_oParticleProps.vVelocityVariation[0], _oParticleProps.vVelocityVariation[2], Random::Float());
	oParticle.vVelocity.y += glm::lerp(_oParticleProps.vVelocityVariation[1], _oParticleProps.vVelocityVariation[3], Random::Float());
	
	oParticle.oParticleProps.fSizeBegin += glm::lerp(_oParticleProps.vSizeVariation[0], _oParticleProps.vSizeVariation[1], Random::Float());
	oParticle.fSpin = Random::Float() * 2.0f * glm::pi<float>();
	oParticle.fLifeRemaining = _oParticleProps.fLifeTime;
	oParticle.bActive = true;

	m_uPoolIndex = --m_uPoolIndex % m_tParticlePool.size();
}
