/*
 * gWebPlatform.h
 *
 * Registers web as a platform with the engine. Defining the backend is all a
 * platform plugin has to do, the engine picks it up through gBasePlatform.
 */

#ifndef GWEBPLATFORM_H_
#define GWEBPLATFORM_H_

#include "gBasePlatform.h"

class gWebPlatform : public gBasePlatform {
public:
	gBaseWindow* createWindow() override;
};

#endif /* GWEBPLATFORM_H_ */
