# Render Setup

While it would be easier to copy a render setup from another app or example a simple setup could be defined manually like this:

```cpp
std::vector<mist::FramebufferTextureProperties> attachments = {
	{ mist::TextureFormat::RGBA8, mist::FramebufferTextureUsage::COLOR },
	{ mist::TextureFormat::DEPTH32_STENCIL8, mist::FramebufferTextureUsage::DEPTH },
	{ mist::TextureFormat::RGBA8, mist::FramebufferTextureUsage::OUTPUT }
};
mist::FramebufferProperties properties;
properties.type = mist::FramebufferType::SINGLE;
properties.attachments = attachments;
properties.width = 1280;
properties.height = 720;
properties.isReadable = true;
renderData = mist::RenderData::Create(properties);
sceneFramebufferID = parent->AddTexture(renderData);
```

This will be created with input attachments to allow read access to depth and color buffers to do post processing effects.

But in case of not requiring input attachments a setup like this would work:

```cpp
std::vector<mist::FramebufferTextureProperties> attachments = {
	{ mist::TextureFormat::RGBA8, mist::FramebufferTextureUsage::OUTPUT },
	{ mist::TextureFormat::DEPTH32_STENCIL8, mist::FramebufferTextureUsage::DEPTH }
};
mist::FramebufferProperties properties;
properties.type = mist::FramebufferType::SINGLE;
properties.attachments = attachments;
properties.width = 1280;
properties.height = 720;
renderData = mist::RenderData::Create(properties);
framebufferID = parent->AddTexture(renderData);
```

## Framebuffer Texture Usage

There are 3 usage enums:

`mist::FramebufferTextureUsage::COLOR`
 - This is for a color attachment used in input attachments.

`mist::FramebufferTextureUsage::DEPTH`
 - This is for depth attachments and can be used whether input attachments are used or not.

`mist::FramebufferTextureUsage::OUTPUT`:
 - This is the final image for frame is written to and is then displayed to the user.