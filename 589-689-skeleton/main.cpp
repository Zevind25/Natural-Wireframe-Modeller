#include <iostream>
#include <string>
#include <list>
#include <vector>
#include <limits>
#include <functional>
#include <unordered_map>

// Window.h `#include`s ImGui, GLFW, and glad in correct order.
#include "Window.h"

//my includes
#include "Wireframe.h"

#include "GLDebug.h"
#include "Log.h"
#include "ShaderProgram.h"
#include "Shader.h"
#include "Texture.h"
#include "Camera.h"

#include "glm/glm.hpp"
#include "glm/gtc/type_ptr.hpp"

// EXAMPLE CALLBACKS
class Callbacks3D : public CallbackInterface {

public:
	// Constructor. We use values of -1 for attributes that, at the start of
	// the program, have no meaningful/"true" value.
	Callbacks3D(ShaderProgram& shader, int screenWidth, int screenHeight)
		: shader(shader)
		, camera(glm::radians(45.f), glm::radians(45.f), 3.0)
		, aspect(1.0f)
		, rightMouseDown(false)
		, mouseOldX(-1.0)
		, mouseOldY(-1.0)
		, screenWidth(screenWidth)
		, screenHeight(screenHeight)
	{
		updateUniformLocations();
	}

	//MARK: camera movement

	virtual void keyCallback(int key, int scancode, int action, int mods) {
		if (key == GLFW_KEY_R && action == GLFW_PRESS) {
			shader.recompile();
			updateUniformLocations();
		}
		//TODO: add camera movement controls
		if (key == GLFW_KEY_W && action == GLFW_PRESS)  {
			
		}
		if (key == GLFW_KEY_A && action == GLFW_PRESS) {
			
		}
		if (key == GLFW_KEY_S && action == GLFW_PRESS) {
			
		}
		if (key == GLFW_KEY_D && action == GLFW_PRESS) {
			
		}
	}

	virtual void mouseButtonCallback(int button, int action, int mods) {
		// If we click the mouse on the ImGui window, we don't want to log that
		// here. But if we RELEASE the mouse over the window, we do want to
		// know that!
		auto& io = ImGui::GetIO();
		if (io.WantCaptureMouse && action == GLFW_PRESS) return;

		if (button == GLFW_MOUSE_BUTTON_RIGHT) {
			if (action == GLFW_PRESS)			rightMouseDown = true;
			else if (action == GLFW_RELEASE)	rightMouseDown = false;
		}
	}

	// Updates the screen width and height, in screen coordinates
	// (not necessarily the same as pixels)
	virtual void windowSizeCallback(int width, int height) {
		screenWidth = width;
		screenHeight = height;
		aspect = float(width) / float(height);
	}

	virtual void cursorPosCallback(double xpos, double ypos) {
		if (rightMouseDown) {
			camera.incrementTheta(ypos - mouseOldY);
			camera.incrementPhi(xpos - mouseOldX);
		}
		mouseOldX = xpos;
		mouseOldY = ypos;
	}
	virtual void scrollCallback(double xoffset, double yoffset) {
		camera.incrementR(yoffset);
	}

	void viewPipeline() {
		glm::mat4 M = glm::mat4(1.0);

		glm::mat4 T = glm::translate(glm::mat4(1.0f), glm::vec3(100.0f, -50.0f, -200.0f));
		glm::mat4 R = glm::rotate(glm::mat4(1.0f), glm::radians(25.0f), glm::vec3(0.5f, 0.5f, 0.0f));

		glm::mat4 V = R * T * camera.getView();
		glm::mat4 P = glm::perspective(glm::radians(45.0f), aspect, 0.01f, 1000.0f);

		glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(M));
		glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(V));
		glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(P));
	}

	void updateShadingUniforms(
		const glm::vec3& lightPos, const glm::vec3& lightCol,
		const glm::vec3& diffuseCol, float ambientStrength, bool texExistence
	)
	{
		// Like viewPipeline(), this function assumes shader.use() was called before.
		glUniform3f(lightPosLoc, lightPos.x, lightPos.y, lightPos.z);
		glUniform3f(lightColLoc, lightCol.r, lightCol.g, lightCol.b);
		glUniform3f(diffuseColLoc, diffuseCol.r, diffuseCol.g, diffuseCol.b);
		glUniform1f(ambientStrengthLoc, ambientStrength);
		glUniform1i(texExistenceLoc, (int)texExistence);
	}

	// Converts the cursor position from screen coordinates to GL coordinates
	// and returns the result.
	glm::vec2 getCursorPosGL() {
		glm::vec2 screenPos(mouseOldX, mouseOldY);
		// Interpret click as at centre of pixel.
		glm::vec2 centredPos = screenPos + glm::vec2(0.5f, 0.5f);
		// Scale cursor position to [0, 1] range.
		glm::vec2 scaledToZeroOne = centredPos / glm::vec2(screenWidth, screenHeight);

		glm::vec2 flippedY = glm::vec2(scaledToZeroOne.x, 1.0f - scaledToZeroOne.y);

		// Go from [0, 1] range to [-1, 1] range.
		return 2.f * flippedY - glm::vec2(1.f, 1.f);
	}


	Camera camera;
private:
	// Uniform locations do not, ordinarily, change between frames.
	// However, we may need to update them if the shader is changed and recompiled.
	void updateUniformLocations() {
		mLoc = glGetUniformLocation(shader, "M");
		vLoc = glGetUniformLocation(shader, "V");
		pLoc = glGetUniformLocation(shader, "P");;
		lightPosLoc = glGetUniformLocation(shader, "lightPos");;
		lightColLoc = glGetUniformLocation(shader, "lightCol");;
		diffuseColLoc = glGetUniformLocation(shader, "diffuseCol");;
		ambientStrengthLoc = glGetUniformLocation(shader, "ambientStrength");;
		texExistenceLoc = glGetUniformLocation(shader, "texExistence");;
	}

	int screenWidth;
	int screenHeight;

	bool rightMouseDown;
	float aspect;
	double mouseOldX;
	double mouseOldY;

	// Uniform locations
	GLint mLoc;
	GLint vLoc;
	GLint pLoc;
	GLint lightPosLoc;
	GLint lightColLoc;
	GLint diffuseColLoc;
	GLint ambientStrengthLoc;
	GLint texExistenceLoc;

	ShaderProgram& shader;

};

int main() {
	Log::debug("Starting main");

	// WINDOW
	glfwInit();
	Window window(800, 800, "CPSC 589/689"); // could set callbacks at construction if desired

	GLDebug::enable();

	//MARK: windows vs linux

	// SHADERS
	//FIXME: I EDITED THIS BECAUSE MINE BUILDS DIFFERENTLY. SWAP THE COMMENTS FOR SUBMISSION
	//CURRENT ACTIVE VERSION IS THE VERSION THAT WORKS ON MY PC
	 ShaderProgram shader("shaders/test.vert", "shaders/test.frag");
	//ShaderProgram shader("../shaders/test.vert", "../shaders/test.frag");

	auto cb = std::make_shared<Callbacks3D>(shader, window.getWidth(), window.getHeight());
	// CALLBACKS
	window.setCallbacks(cb);

	window.setupImGui(); // Make sure this call comes AFTER GLFW callbacks set.

	//the location of the file (for exporting purposes)
	std::string fileLocation;

	//MARK: models import

	// A "dictionary" that maps models' ImGui display names to their ModelInfo.
	// Because ModelInfo has no default constructor
	// (and there's no good one for it in its current form)
	// We have to use .at() and .emplace() instead of "[]" notation.
	// See: https://stackoverflow.com/questions/29826155/why-a-default-constructor-is-needed-using-unordered-map-and-tuple
	std::unordered_map<std::string, ModelInfo> models;
	// models.emplace("Test Triangle", ModelInfo("../models/testTri.obj"));
	// models.emplace("Test Cube", ModelInfo("../models/testCube.obj"));
	models.emplace("1", ModelInfo("../models/art/dryopithecusTri.obj"));
	models.emplace("2", ModelInfo("../models/art/aAfarensisTri.obj"));
	models.emplace("3", ModelInfo("../models/art/homoErectusGeorgicusTri.obj"));
	models.emplace("4", ModelInfo("../models/art/neandrathalTri.obj"));
	models.emplace("5", ModelInfo("../models/art/humanTri.obj"));
	std::string currentModelName = "1";
	// models.emplace("Test 3 Triangles", ModelInfo("../models/test3Tri.obj"));
	// models.emplace("Cow", ModelInfo("../models/spot/spot_triangulated.obj"));
	// models.emplace("Fish", ModelInfo("../models/blub/blub_triangulated.obj"));
	// models.emplace("Torus", ModelInfo("../models/torus.obj"));
	// models.emplace("Exported", ModelInfo("../models/testExport.obj"));

	ModelInfo wireframeModel;

	//TODO: (if i want to later) for each loop going through all the files in the models folder and auto adding them to correct lists

	// Select first model by default.
	std::string selectedModelName = models.begin()->first;
	models.at(selectedModelName).bind(); // Bind it.

	// A "dictionary" that maps textures' ImGui display names to their Texture.
	// Because Texture has no default constructor
	// (and there's no good one for it in its current form)
	// We have to use .at() and .emplace() instead of "[]" notation.
	// See: https://stackoverflow.com/questions/29826155/why-a-default-constructor-is-needed-using-unordered-map-and-tuple
	std::unordered_map<std::string, Texture> textures;
	textures.emplace("Cow", Texture("../textures/spot/spot_texture.png", GL_LINEAR));
	textures.emplace("Fish", Texture("../textures/blub/blub_texture.png", GL_LINEAR));
	const std::string noTexName = "None";

	// Select first texture by default.
	std::string selectedTexName = textures.begin()->first;
	textures.at(selectedTexName).bind(); // Bind it.

	//FIXME: my wireframe version won't support tex coords (probably) ->idk if i need to do anything here
	// Say we're using textures (if the model supports them).
	// bool texExistence = models.at(selectedModelName).hasUVs();
	bool texExistence = false;

	// Some variables for shading that ImGui may alter.
	bool enableLightingControls = false;
	glm::vec3 lightPos(0.f, 131, 209);
	glm::vec3 lightCol(1.f);
	glm::vec3 diffuseCol(1.f, 0.f, 0.f);
	float ambientStrength = 0.035f;
	bool simpleWireframe = false;

	//mode dict
	std::unordered_map<int, std::string> mode = {{0,"Regular Mode"}, {1,"Basic Wireframe"}, {2,"Natural Wireframe"}};

	int selectedModeIndex = 0;
	bool modelUpdate = false;
	std::string selectedModeName = mode.at(selectedModeIndex);

	//MARK: user controls

	//user controls
	int wireRoundness = 3;
	float wireThickness = 1;
	float bSplineStepSize = 0.06f;
	bool editPointMode = false;
	//element 0 = inner half edge added to skip list
	//element 1 = inner edge pair added to skip list
	//element 2 = % skipped half edges
	//element 3 = % skipped of skipped half edges
	std::vector<int> densityReductionVec = {1, 1, 99, 96};
	int order = 20;
	int maxSplineLength = 100;

	// Set the initial, default values of the shading uniforms.
	shader.use();
	cb->updateShadingUniforms(lightPos, lightCol, diffuseCol, ambientStrength, texExistence);


	// RENDER LOOP
	while (!window.shouldClose()) {
		glfwPollEvents();

		// Three functions that must be called each new frame.
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ImGui::Begin("Settings");

		bool change = false; // Whether any ImGui variable's changed.

		//MARK: model select

		// A drop-down box for choosing the 3D model to render.
		if (ImGui::BeginCombo("Model", selectedModelName.c_str()))
		{
			// Iterate over our dictionary's key-val pairs.
			for (auto& keyVal : models) {
				// Check if this key (a model display name) was last selected.
				const bool isSelected = (selectedModelName == keyVal.first);

				// Now check if the user is currently selecting that model.
				// The use of "isSelected" just changes the colour of the box.
				if (ImGui::Selectable(keyVal.first.c_str(), isSelected))
				{
					//no need to actually do anything if nothing has changed
					if (selectedModelName != keyVal.first) {
					
						selectedModelName = keyVal.first;
						keyVal.second.bind(); // Bind the selected model.
						modelUpdate = true;
					}
				}
				// Sets the initial focus when the combo is opened
				if (isSelected) ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}

		//MARK: texture select

		// Only display the texture dropdown if applicable.
		if (models.at(selectedModelName).hasUVs()) {
			// A drop-down box for choosing the texture to use.
			if (ImGui::BeginCombo("Texture", selectedTexName.c_str()))
			{
				// First, display an option to select NO texture!
				const bool noneSelected = selectedTexName == noTexName;
				if (ImGui::Selectable(noTexName.c_str(), noneSelected))
				{
					selectedTexName = noTexName;
				}
				if (noneSelected) ImGui::SetItemDefaultFocus();

				// Then, present our dictionary's contents as other texture options.
				for (auto& keyVal : textures) {
					// Check if this key (a model display name) was last selected.
					const bool isSelected = (selectedTexName == keyVal.first);
					// Now check if the user is currently selecting that texture.
					// The use of "isSelected" just changes the colour of the box.
					if (ImGui::Selectable(keyVal.first.c_str(), isSelected))
					{
						//no need to actually do anything if nothing has changed
						if (selectedTexName != keyVal.first) {
							selectedTexName = keyVal.first;
							keyVal.second.bind(); // Bind the selected texture.
							change = true;
						}
					}
					// Sets the initial focus when the combo is opened
					if (isSelected) ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
		}

		// We'll only render with a texture if the model has UVs and a texture was chosen.
		texExistence = (models.at(selectedModelName).hasUVs() && selectedTexName != noTexName);

		// If a texture is not in use, the user can pick the diffuse colour.
		if (!texExistence) change |= ImGui::ColorEdit3("Diffuse colour", glm::value_ptr(diffuseCol));

		// lighting control toggle
		change |= ImGui::Checkbox("Enable Lighting Controls", &enableLightingControls);
		if (enableLightingControls) {
			change |= ImGui::DragFloat3("Light's position", glm::value_ptr(lightPos));
			change |= ImGui::ColorEdit3("Light's colour", glm::value_ptr(lightCol));
			change |= ImGui::SliderFloat("Ambient strength", &ambientStrength, 0.0f, 1.f);
			// change |= ImGui::Checkbox("Simple wireframe", &simpleWireframe);
		}

		//MARK: mode select

		// A drop-down box for choosing the display mode
		if (ImGui::BeginCombo("Mode", selectedModeName.c_str())) {

			// Then, present our dictionary's contents as other texture options.
			for (int i = 0; i < mode.size(); i++) {
				// Check if this key (a model display name) was last selected.
				const bool isSelected = (selectedModeName == mode.at(i));
				// Now check if the user is currently selecting that texture.
				// The use of "isSelected" just changes the colour of the box.
				if (ImGui::Selectable(mode.at(i).c_str(), isSelected))
				{
					//no need to actually do anything if nothing has changed
					if (selectedModeName != mode.at(i)) {
						selectedModeName = mode.at(i);
						selectedModeIndex = i;
						modelUpdate = true;
					}
				}
				// Sets the initial focus when the combo is opened
				if (isSelected) ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}

		//MARK: wireframe UI

		//this means we have a wireframe mode selected
		if (selectedModeIndex != 0) {

			//show a slider for number of points in "pipes"
				//how round do i want the "wires" in the wireframe
			modelUpdate |= ImGui::SliderInt("Roundness of wires", &wireRoundness, 3, 10);

			//slider for wire thickness
				//will probably cause errors if too thick so that wires overlap (with the 3d mesh)
			if (modelUpdate |= ImGui::SliderFloat("Thickness of wires", &wireThickness, 0.01f, 1.0f)) {
				
				//step size
				float step = 0.005f;

				//snap to nearest step
				wireThickness = round(wireThickness / step) * step;
			}

			//MARK: natural wireframe UI

			//paramaters for the smoothness of the curve of the wire
			if (selectedModeIndex == 2) {

				modelUpdate |= ImGui::SliderInt("Max Spline Length", &maxSplineLength, 3, 20);

				modelUpdate |= ImGui::SliderInt("Order of Curves", &order, 3, maxSplineLength);

				modelUpdate |= ImGui::SliderFloat("Bspline step size (Smoothness of wire curve)", &bSplineStepSize, 0.005, 0.1);

				//density reduction
				//TODO: might move out so that can reduce for both regular and natural wireframe
				bool densityReduction1 = densityReductionVec[0];
				bool densityReduction2 = densityReductionVec[1];
				if (ImGui::Checkbox("Simple Density Reduction", &densityReduction1)) {
					densityReductionVec[0] = densityReduction1;

					modelUpdate  = true;
				}
				if (densityReductionVec[0]) {
					if (ImGui::Checkbox("Medium Density Reduction", &densityReduction2)) {
						densityReductionVec[1] = densityReduction2;

						modelUpdate  = true;
					}

				}else {
					
					densityReductionVec[1] = 0;
				}

				if (densityReductionVec[1]) {
					modelUpdate |= ImGui::SliderInt("Large Density Reduction", &densityReductionVec[2], 0, 99);

					if (densityReductionVec[2]) {
						modelUpdate |= ImGui::SliderInt("EXTREME Density Reduction", &densityReductionVec[3], 0, 99);
					}else {
						densityReductionVec[3] = 0;
					}
				}else {

					//making sure if density reduction is turned off, its not hidden in the bg
					densityReductionVec[2] = 0;
				}
			}

			//if the regenerate wireframe button is clicked
			if (ImGui::Button("Regenerate wireframe")) {
				
				modelUpdate = true;
			}
		}

		//MARK: misc UI

		// change |= ImGui::Checkbox("Edit the Points", &editPointMode);
		if (ImGui::Checkbox("Edit the Points", &editPointMode)) {
			if (densityReductionVec[3] == 96) {
				densityReductionVec[3] = 85;
			}else if (densityReductionVec[3] == 85) {
				densityReductionVec[3] = 70;
			}else if (densityReductionVec[3] == 70) {
				densityReductionVec[3] = 60;
			}else if (densityReductionVec[3] == 60) {
				densityReductionVec[3] = 40;
			}

			if (densityReductionVec[3] == 40) {
				currentModelName = std::to_string(std::stoi(currentModelName) + 1);
				selectedModelName = currentModelName;
				models.at(selectedModelName).bind();
				selectedModeIndex = 2;
				densityReductionVec[3] = 96;
			}
			modelUpdate = true;
		}

		if (selectedModeIndex != 0) {
			if (ImGui::Button("Export OBJ")) {

				ConvertWireframeToOBJ(&wireframeModel, fileLocation);
			}
		}

		// Framerate display, in case you need to debug performance.
		ImGui::Text("Average %.1f ms/frame (%.1f fps)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
		ImGui::End();
		ImGui::Render();

		glEnable(GL_LINE_SMOOTH);
		glEnable(GL_FRAMEBUFFER_SRGB);
		glClearColor(.5f, .5f, .5f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
		glPolygonMode(GL_FRONT_AND_BACK, (simpleWireframe ? GL_LINE : GL_FILL) );

		shader.use();

		//MARK: if model update

		//the actual conversion to wireframe models
		if (modelUpdate) {
			if (selectedModeIndex == 1) {

				//TODO: check the normals right here
					//idr what this means but im scared to remove it
				wireframeModel = ConvertModelToWireframe(wireRoundness, wireThickness, &models[selectedModelName]);
				wireframeModel.bind();

			}else if (selectedModeIndex == 2) {

				wireframeModel = ConvertModelToNaturalWireframe(wireRoundness, bSplineStepSize, wireThickness, &models[selectedModelName], &densityReductionVec, order, maxSplineLength);
				wireframeModel.bind();
			}else {

				models.at(selectedModelName).bind();
			}
			modelUpdate = false;
		}

		//MARK: if change

		if (change) {

			// If any of our shading values was updated, we need to update the
			// respective GLSL uniforms.
			cb->updateShadingUniforms(lightPos, lightCol, diffuseCol, ambientStrength, texExistence);

			change = false;
		}
		cb->viewPipeline();

		if (selectedModeIndex == 0) {
			glDrawArrays(GL_TRIANGLES, 0, GLsizei(models.at(selectedModelName).numVerts()));
		}else {
			glDrawArrays(GL_TRIANGLES, 0, GLsizei(wireframeModel.numVerts()));
		}

		glDisable(GL_FRAMEBUFFER_SRGB); // disable sRGB for things like imgui

		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		window.swapBuffers();
	}

	// Cleanup
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwTerminate();
	return 0;
}
