layout(std140, set = 0, binding = 0) uniform CameraData {
	uniform mat4 ViewMatrix;
	uniform mat4 ProjectionMatrix;
	uniform vec3 CameraPosition;
	uniform vec2 DepthParams;
} cameraData;

// While each shaders could just write these out each time this is easier to work with
mat4 VPMatrix	= cameraData.ProjectionMatrix * cameraData.ViewMatrix;
mat4 IVPMatrix	= inverse(VPMatrix);
mat4 IVMatrix 	= inverse(cameraData.ViewMatrix);
mat4 IPMatrix	= inverse(cameraData.ProjectionMatrix);