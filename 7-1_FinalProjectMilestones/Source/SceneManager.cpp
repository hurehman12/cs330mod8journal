///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0);

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glDeleteTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(bFound);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for configuring the various material
 *  settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// simple material for floor
	OBJECT_MATERIAL floorMaterial;
	floorMaterial.ambientColor = glm::vec3(0.3f, 0.3f, 0.3f);
	floorMaterial.ambientStrength = 0.15f;
	floorMaterial.diffuseColor = glm::vec3(0.35f, 0.35f, 0.35f);
	floorMaterial.specularColor = glm::vec3(0.2f, 0.2f, 0.2f);
	floorMaterial.shininess = 10.0f;
	floorMaterial.tag = "floor";
	m_objectMaterials.push_back(floorMaterial);

	// wood material
	OBJECT_MATERIAL woodMaterial;
	woodMaterial.ambientColor = glm::vec3(0.4f, 0.3f, 0.2f);
	woodMaterial.ambientStrength = 0.2f;
	woodMaterial.diffuseColor = glm::vec3(0.5f, 0.4f, 0.3f);
	woodMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);
	woodMaterial.shininess = 5.0f;
	woodMaterial.tag = "wood";
	m_objectMaterials.push_back(woodMaterial);

	// metal material
	OBJECT_MATERIAL metalMaterial;
	metalMaterial.ambientColor = glm::vec3(0.3f, 0.3f, 0.3f);
	metalMaterial.ambientStrength = 0.3f;
	metalMaterial.diffuseColor = glm::vec3(0.6f, 0.6f, 0.6f);
	metalMaterial.specularColor = glm::vec3(0.5f, 0.5f, 0.5f);
	metalMaterial.shininess = 50.0f;
	metalMaterial.tag = "metal";
	m_objectMaterials.push_back(metalMaterial);

	// plastic material
	OBJECT_MATERIAL plasticMaterial;
	plasticMaterial.ambientColor = glm::vec3(0.2f, 0.2f, 0.2f);
	plasticMaterial.ambientStrength = 0.2f;
	plasticMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.3f);
	plasticMaterial.specularColor = glm::vec3(0.15f, 0.15f, 0.15f);
	plasticMaterial.shininess = 8.0f;
	plasticMaterial.tag = "plastic";
	m_objectMaterials.push_back(plasticMaterial);
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// turn lighting on in the shader
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// light 1 - main top light
	m_pShaderManager->setVec3Value("lightSources[0].position", 0.0f, 10.0f, 0.0f);
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", 0.05f, 0.05f, 0.05f);
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", 0.50f, 0.50f, 0.50f);
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", 0.20f, 0.20f, 0.20f);
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 20.0f);
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.15f);

	// light 2 - secondary upper light from the back
	m_pShaderManager->setVec3Value("lightSources[1].position", 0.0f, 8.0f, -6.0f);
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", 0.03f, 0.03f, 0.03f);
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", 0.25f, 0.25f, 0.25f);
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", 0.10f, 0.10f, 0.10f);
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 18.0f);
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.08f);

	// light 3 - left side fill light
	m_pShaderManager->setVec3Value("lightSources[2].position", -6.0f, 4.0f, 0.0f);
	m_pShaderManager->setVec3Value("lightSources[2].ambientColor", 0.02f, 0.01f, 0.015f);
	m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", 0.16f, 0.10f, 0.12f);
	m_pShaderManager->setVec3Value("lightSources[2].specularColor", 0.08f, 0.05f, 0.06f);
	m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 16.0f);
	m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.06f);

	// light 4 - right side fill light
	m_pShaderManager->setVec3Value("lightSources[3].position", 6.0f, 4.0f, 0.0f);
	m_pShaderManager->setVec3Value("lightSources[3].ambientColor", 0.02f, 0.02f, 0.02f);
	m_pShaderManager->setVec3Value("lightSources[3].diffuseColor", 0.14f, 0.14f, 0.14f);
	m_pShaderManager->setVec3Value("lightSources[3].specularColor", 0.06f, 0.06f, 0.06f);
	m_pShaderManager->setFloatValue("lightSources[3].focalStrength", 16.0f);
	m_pShaderManager->setFloatValue("lightSources[3].specularIntensity", 0.05f);
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	DefineObjectMaterials();
	SetupSceneLights();

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();

	CreateGLTexture("wood.jpg", "wood");
	CreateGLTexture("metal.jpg", "metal");
	CreateGLTexture("marble.jpg", "marble");
	CreateGLTexture("plastic.jpg", "plastic");

	BindGLTextures();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/******************************************************************/
	// floor / plane
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderTexture("marble");
	SetShaderMaterial("floor");
	SetTextureUVScale(4.0f, 4.0f);
	m_basicMeshes->DrawPlaneMesh();

	/******************************************************************/
	// tabletop
	scaleXYZ = glm::vec3(6.0f, 0.4f, 4.0f);
	positionXYZ = glm::vec3(0.0f, 2.5f, 0.0f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("wood");
	SetShaderMaterial("wood");
	SetTextureUVScale(2.0f, 2.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// front left table leg
	scaleXYZ = glm::vec3(0.25f, 2.5f, 0.25f);
	positionXYZ = glm::vec3(-2.5f, 0.0f, 1.5f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("metal");
	SetShaderMaterial("metal");
	SetTextureUVScale(1.0f, 3.0f);
	m_basicMeshes->DrawCylinderMesh();

	/******************************************************************/
	// front right table leg
	positionXYZ = glm::vec3(2.5f, 0.0f, 1.5f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("metal");
	SetShaderMaterial("metal");
	SetTextureUVScale(1.0f, 3.0f);
	m_basicMeshes->DrawCylinderMesh();

	/******************************************************************/
	// back left table leg
	positionXYZ = glm::vec3(-2.5f, 0.0f, -1.5f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("metal");
	SetShaderMaterial("metal");
	SetTextureUVScale(1.0f, 3.0f);
	m_basicMeshes->DrawCylinderMesh();

	/******************************************************************/
	// back right table leg
	positionXYZ = glm::vec3(2.5f, 0.0f, -1.5f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("metal");
	SetShaderMaterial("metal");
	SetTextureUVScale(1.0f, 3.0f);
	m_basicMeshes->DrawCylinderMesh();

	/******************************************************************/
	// monitor 1 - screen
	scaleXYZ = glm::vec3(1.8f, 1.0f, 0.1f);
	positionXYZ = glm::vec3(-1.4f, 3.6f, 0.0f);

	SetTransformations(scaleXYZ, 0.0f, 10.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// monitor 1 - stand
	scaleXYZ = glm::vec3(0.1f, 0.7f, 0.1f);
	positionXYZ = glm::vec3(-1.4f, 2.4f, -0.1f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	m_basicMeshes->DrawCylinderMesh();

	/******************************************************************/
	// monitor 1 - base
	scaleXYZ = glm::vec3(0.5f, 0.05f, 0.3f);
	positionXYZ = glm::vec3(-1.4f, 2.7f, -0.1f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// monitor 2 - screen
	scaleXYZ = glm::vec3(1.4f, 1.0f, 0.1f);
	positionXYZ = glm::vec3(0.4f, 3.6f, 0.0f);

	SetTransformations(scaleXYZ, 0.0f, -10.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// monitor 2 - stand
	scaleXYZ = glm::vec3(0.1f, 0.7f, 0.1f);
	positionXYZ = glm::vec3(0.4f, 2.4f, -0.1f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	m_basicMeshes->DrawCylinderMesh();

	/******************************************************************/
	// monitor 2 - base
	scaleXYZ = glm::vec3(0.5f, 0.05f, 0.3f);
	positionXYZ = glm::vec3(0.4f, 2.75f, -0.1f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// keyboard body
	scaleXYZ = glm::vec3(1.3f, 0.08f, 0.45f);
	positionXYZ = glm::vec3(-0.4f, 2.72f, 1.0f);

	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// keyboard top surface
	scaleXYZ = glm::vec3(1.2f, 0.02f, 0.38f);
	positionXYZ = glm::vec3(-0.4f, 2.79f, 1.02f);

	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderMaterial("plastic");
	SetShaderColor(0.08f, 0.08f, 0.08f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// keyboard keys - row 1
	scaleXYZ = glm::vec3(0.12f, 0.015f, 0.05f);
	SetShaderMaterial("plastic");
	SetShaderColor(0.15f, 0.15f, 0.15f, 1.0f);

	positionXYZ = glm::vec3(-0.85f, 2.82f, 0.88f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.68f, 2.82f, 0.88f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.51f, 2.82f, 0.88f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.34f, 2.82f, 0.88f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.17f, 2.82f, 0.88f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(0.00f, 2.82f, 0.88f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// keyboard keys - row 2
	scaleXYZ = glm::vec3(0.12f, 0.015f, 0.05f);
	SetShaderMaterial("plastic");
	SetShaderColor(0.15f, 0.15f, 0.15f, 1.0f);

	positionXYZ = glm::vec3(-0.85f, 2.82f, 0.98f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.68f, 2.82f, 0.98f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.51f, 2.82f, 0.98f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.34f, 2.82f, 0.98f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.17f, 2.82f, 0.98f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(0.00f, 2.82f, 0.98f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// keyboard keys - row 3
	scaleXYZ = glm::vec3(0.12f, 0.015f, 0.05f);
	SetShaderMaterial("plastic");
	SetShaderColor(0.15f, 0.15f, 0.15f, 1.0f);

	positionXYZ = glm::vec3(-0.85f, 2.82f, 1.08f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.68f, 2.82f, 1.08f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.51f, 2.82f, 1.08f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.34f, 2.82f, 1.08f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(-0.17f, 2.82f, 1.08f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	positionXYZ = glm::vec3(0.00f, 2.82f, 1.08f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// keyboard spacebar
	scaleXYZ = glm::vec3(0.38f, 0.015f, 0.05f);
	positionXYZ = glm::vec3(-0.42f, 2.82f, 1.18f);
	SetTransformations(scaleXYZ, 8.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// mouse body
	scaleXYZ = glm::vec3(0.18f, 0.08f, 0.28f);
	positionXYZ = glm::vec3(0.65f, 2.78f, 1.0f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	m_basicMeshes->DrawTaperedCylinderMesh();

	/******************************************************************/
	// pc tower - outer body
	scaleXYZ = glm::vec3(0.9f, 1.8f, 1.4f);
	positionXYZ = glm::vec3(2.2f, 3.2f, -0.8f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderTexture("plastic");
	SetShaderMaterial("plastic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// pc tower - front accent panel
	scaleXYZ = glm::vec3(0.82f, 1.55f, 0.04f);
	positionXYZ = glm::vec3(2.2f, 3.25f, -0.08f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderMaterial("plastic");
	SetShaderColor(0.10f, 0.10f, 0.10f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	/******************************************************************/
	// pc tower - tempered glass side panel
	scaleXYZ = glm::vec3(1.30f, 1.45f, 0.03f);
	positionXYZ = glm::vec3(1.74f, 3.25f, -0.8f);

	glDepthMask(GL_FALSE);
	SetTransformations(scaleXYZ, 0.0f, 90.0f, 0.0f, positionXYZ);
	SetShaderMaterial("plastic");
	SetShaderColor(0.14f, 0.18f, 0.22f, 0.30f);
	m_basicMeshes->DrawBoxMesh();
	glDepthMask(GL_TRUE);

	// reset back to default UV scale after drawing textured objects
	SetTextureUVScale(1.0f, 1.0f);
}