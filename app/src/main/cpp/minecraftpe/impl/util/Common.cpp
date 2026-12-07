#include <util/Common.hpp>
#include <util/Util.hpp>

//Text of the main menu. The network version (getGameVersionStringNet) is not changed: the servers and the MCO use it.
std::string Common::getGameVersionString(){
	return "1.5.0 - Classic Era Beta 2";
}

std::string Common::getGameVersionStringNet(){
	return Util::toString(0) + '.' + Util::toString(8) + '.' + Util::toString(1);
}
