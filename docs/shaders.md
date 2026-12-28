# Shaders

## Notes
- Currently only vertex and fragment shaders have been tested to work but the compiler should in theory be able to handle others such as compute shaders.
- Currently only .glsl shaders are supported I may look at doing others in the future.

## The docs
Shaders are all held in a single file and the stages are denoted by '#type' followed by the stage name.
```glsl
#type vertex
#version 460 core
#include engine/cameraData.glsl

layout(location = 0) in vec3 Position;
layout(location = 1) in vec3 Normal;
...
```

## UBOs
There is some default engine assets that include basic UBOs that the engine can provide automatically and are set to use set 0. If you require them to use different sets/bindings for any reason you will have to simply copy the include in and modify it within your own shader.

For more info on the engine assets look here [Engine Asset Documentation](engine-assets.md)

## Culling
At the start of the shader you can define '#cullmode' followed by either 'back', 'front', or 'off'. Which will then use that as its culling setting in engine.

```glsl
#cullmode off
#type vertex
#version 460 core
#include engine/cameraData.glsl

layout(location = 0) in vec3 Position;
layout(location = 1) in vec3 Normal;
...
```

## Depth testing
Depth testing currently can only be turned on or off via defining '#depthtest' and setting it to 'true' or 'false'.

```glsl
#depthtesting false
#type vertex
#version 460 core
#include engine/cameraData.glsl

layout(location = 0) in vec3 Position;
layout(location = 1) in vec3 Normal;
...
```

## Post Processing Shaders
Accessing the color and depth input attachment data can be done via '#include engine/ColorData.glsl' or '#include engine/depthData.glsl'. 

For example the depthview.glsl shader uses this within its fragment shader:
```glsl
#type fragment
#version 460 core
#include engine/colorData.glsl

layout(location = 0) out vec4 color;

void main() {
	vec4 col = subpassLoad(colorInput);
	col.rgb = 1.0 - col.rgb;
	color = col;
}
```

These simply are shorthand includes for a default subpassInput that assumes that the first attachment (index of 0) is a color attachment and the depth attachment is the second (index of 1). If done differently you will have to define it explicitly as the 'input_attachment_index'.

```glsl
// colorData.glsl

// Attachment index must equal the color attachment index typically this is 0
layout(input_attachment_index = 0, binding = 4, set = 0) uniform subpassInput colorInput;

// To access color
// vec4 col = subpassLoad(colorInput);
```

Additionally, for the vertex input within a post processing/fullscreen shader a simple setup that will work is this:

```glsl
#type vertex
#version 460 core

void main() {
    vec2 positions[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );

    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
}
```

For defines it is recommended if not required to use:

```glsl
#subpass 1          // Required
#cullmode off       // Recommended
#depthtest false    // Recommended
```

'#subpass 1' is needed otherwise when the shader is compiled it will default to subpass 0 and likely not function or error. The other simply disable any depth write functionality which is unlikely to ever be required for shaders like this.