#pragma once
#include "Integer.h"

namespace ASL::Mathematics
{
	class NumericODE final
	{
	public:
		enum class Method
		{
			Euler,
			ImprovedEuler,
			Heun2,
			RungeKutta4,
			Midpoint
		};
	};
}

