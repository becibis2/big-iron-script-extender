// Math helpers: JohnnyGuitar Clamp / Lerp / Remap / Sign / HSVtoRGB / RGBtoHSV /
// GetVector3DDistance, JIP fAtan2 / GetMaxOf / GetMinOf.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		// As JohnnyGuitar: below min -> min, else above max -> max. Reversed bounds are not
		// swapped (min wins), unlike std::clamp which would be undefined.
		float Clamp(Static, float a_value, float a_min, float a_max)
		{
			if (a_value < a_min) {
				return a_min;
			}
			return a_value > a_max ? a_max : a_value;
		}

		float Lerp(Static, float a_from, float a_to, float a_t)
		{
			return a_from + (a_to - a_from) * a_t;
		}

		// JG divides by zero when inMin == inMax; Big Iron returns outMin instead.
		float Remap(Static, float a_value, float a_inMin, float a_inMax, float a_outMin, float a_outMax)
		{
			if (a_inMax == a_inMin) {
				return a_outMin;
			}
			return a_outMin + (a_value - a_inMin) * (a_outMax - a_outMin) / (a_inMax - a_inMin);
		}

		std::int32_t Sign(Static, float a_value)
		{
			return (a_value > 0.0f) - (a_value < 0.0f);
		}

		// Degrees, like Papyrus' Math.atan.
		float fAtan2(Static, float a_y, float a_x)
		{
			return std::atan2(a_y, a_x) * 57.29577951308232f;
		}

		float GetVector3DDistance(Static, float a_x1, float a_y1, float a_z1, float a_x2, float a_y2, float a_z2)
		{
			const float dx = a_x2 - a_x1, dy = a_y2 - a_y1, dz = a_z2 - a_z1;
			return std::sqrt(dx * dx + dy * dy + dz * dz);
		}

		float GetMaxOf(Static, std::vector<float> a_values)
		{
			return a_values.empty() ? 0.0f : *std::ranges::max_element(a_values);
		}

		float GetMinOf(Static, std::vector<float> a_values)
		{
			return a_values.empty() ? 0.0f : *std::ranges::min_element(a_values);
		}

		// h in degrees [0,360), s and v in [0,1]; returns [r, g, b] in 0-255.
		// Port of JohnnyGuitar's HSVtoRGB (fn_math.cpp): hue >= 360 counts as 0, s <= 0 is grey.
		std::vector<std::int32_t> HSVtoRGB(Static, float a_h, float a_s, float a_v)
		{
			const double v = a_v, s = a_s;
			double       r = v, g = v, b = v;
			if (s > 0.0) {
				double hh = a_h >= 360.0f ? 0.0 : a_h;
				hh /= 60.0;
				const long   i = static_cast<long>(hh);
				const double ff = hh - i;
				const double p = v * (1.0 - s);
				const double q = v * (1.0 - (s * ff));
				const double t = v * (1.0 - (s * (1.0 - ff)));
				switch (i) {
				case 0: r = v, g = t, b = p; break;
				case 1: r = q, g = v, b = p; break;
				case 2: r = p, g = v, b = t; break;
				case 3: r = p, g = q, b = v; break;
				case 4: r = t, g = p, b = v; break;
				default: r = v, g = p, b = q; break;
				}
			}
			auto to255 = [](double a_f) { return static_cast<std::int32_t>(std::round(a_f * 255.0)); };
			return { to255(r), to255(g), to255(b) };
		}

		// r, g, b in 0-255; returns [h (degrees), s (0-1), v (0-1)].
		// Port of JohnnyGuitar's RGBtoHSV (fn_math.cpp). Inputs are not clamped, as in JG.
		std::vector<float> RGBtoHSV(Static, float a_r, float a_g, float a_b)
		{
			const double r = a_r / 255.0, g = a_g / 255.0, b = a_b / 255.0;
			const double max = std::max({ r, g, b }), min = std::min({ r, g, b });
			const double delta = max - min;
			if (delta < 0.00001 || max <= 0.0) {
				return { 0.0f, 0.0f, static_cast<float>(max) };
			}
			double h;
			if (r >= max) {
				h = (g - b) / delta;
			} else if (g >= max) {
				h = 2.0 + (b - r) / delta;
			} else {
				h = 4.0 + (r - g) / delta;
			}
			h *= 60.0;
			if (h < 0.0) {
				h += 360.0;
			}
			return { static_cast<float>(h), static_cast<float>(delta / max), static_cast<float>(max) };
		}
	}

	void RegisterMath(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "Clamp", Clamp, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "Lerp", Lerp, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "Remap", Remap, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "Sign", Sign, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "fAtan2", fAtan2, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetVector3DDistance", GetVector3DDistance, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMaxOf", GetMaxOf, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetMinOf", GetMinOf, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "HSVtoRGB", HSVtoRGB, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RGBtoHSV", RGBtoHSV, true);
	}
}
