#pragma once

namespace VTX::Renderer::Cache
{
	struct Transparency
	{
		bool sphere	  = false;
		bool cylinder = false;
		bool ribbon	  = false;
		bool ses	  = false;

		bool any() const noexcept { return sphere || cylinder || ribbon || ses; }

		Transparency & operator|=( const Transparency & p_other ) noexcept
		{
			sphere |= p_other.sphere;
			cylinder |= p_other.cylinder;
			ribbon |= p_other.ribbon;
			ses |= p_other.ses;
			return *this;
		}

		bool operator==( const Transparency & ) const = default;
	};
} // namespace VTX::Renderer::Cache
