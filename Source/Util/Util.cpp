#pragma warning(disable:4464)
#pragma warning(disable:5259)
#include "Util.hpp"

#include "../Obj/BreakableObject.h"

const Util::CollisionStack* Util::SingletonBase<Util::CollisionStack>::s_Singleton = nullptr;
const Util::BreakableObjectStack* Util::SingletonBase<Util::BreakableObjectStack>::s_Singleton = nullptr;


void Util::BreakableObjectStack::Update() noexcept {
	for (size_t loop = 0; loop < this->m_Pools.size(); ++loop) {
		auto& p = this->m_Pools.at(loop);
		if (!p || !p->GetIsActive()) {
			this->m_Pools.erase(this->m_Pools.begin() + loop);
			--loop;
		}
	}
}