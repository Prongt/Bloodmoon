#pragma once

#include "BMEngineDevice.h"
#include "BMPCH.h"

namespace BloodMoon
{
	class BMImage
	{
	public:
		static vk::raii::ImageView CreateImageView(const BMDevice& Device, const vk::Image& Image, const vk::Format Format);
	
	};
}