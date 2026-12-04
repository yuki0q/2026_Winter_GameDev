#include "UIBase.h"
#include "../../../Manager/ResourceManager.h"

UIBase::UIBase(void)
	:
	img_(-1),
	active_(false),
	step_(0.0f),
	resMng_(ResourceManager::GetInstance())
{
}

UIBase::~UIBase(void)
{
}

bool UIBase::IsActive(void) const
{
	return active_;
}

void UIBase::SetActive(bool active)
{
	active_ = active;
}

float UIBase::GetStep(void) const
{
	return step_;
}