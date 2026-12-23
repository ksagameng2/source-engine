#ifndef PORTAL2_ECON_UI_COMPAT_H
#define PORTAL2_ECON_UI_COMPAT_H

// This fork does not include the Portal 2 economy UI implementation.
class IEconRootUI
{
public:
	virtual void CloseEconUI() {}
};

inline IEconRootUI *EconUI()
{
	static IEconRootUI s_EconUI;
	return &s_EconUI;
}

#endif
