#pragma once

#include "../../glframework/core.h"

class Camera {
public:
	Camera();
	~Camera();

	glm::mat4 getViewMatrix();
	virtual glm::mat4 getProjectionMatrix();
	virtual void scale(float deltaScale);

public:
	glm::vec3 mPosition{ 10.0f,30.0f,7.0f };
	glm::vec3 mUp{ 1.0f, 0.0f, 0.0f };
	glm::vec3 mRight{ 0.0f,0.0f,1.0f };
};