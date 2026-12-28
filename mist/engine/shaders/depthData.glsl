// Attachment index must equal the depth attachment index typically this is 1
layout(input_attachment_index = 1, binding = 5, set = 0) uniform subpassInput depthInput;

// To access the depth buffer:
// float d = subpassLoad(depthInput).r;