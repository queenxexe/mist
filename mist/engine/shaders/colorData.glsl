// Attachment index must equal the color attachment index typically this is 0
layout(input_attachment_index = 0, binding = 4, set = 0) uniform subpassInput colorInput;

// To access color
// vec4 col = subpassLoad(colorInput);