#include "pch.h"
#include "IpAddress.h"

uint32_t IpAddress::getInt() const
{
	return m_ip;
}

std::string IpAddress::getString() const
{
	unsigned char p1 = (m_ip >> 0) & 0xff;
	unsigned char p2 = (m_ip >> 8) & 0xff;
	unsigned char p3 = (m_ip >> 16) & 0xff;
	unsigned char p4 = (m_ip >> 24) & 0xff;
	return std::to_string(p4) + "." + std::to_string(p3) + "." + std::to_string(p2) + "." + std::to_string(p1);
}

uint32_t IpAddress::Parse(std::string ipAddressString)
{
	uint32_t ip = 0;
	size_t preOff = 0;
	int step = 0;
	for (size_t i = 0; i < ipAddressString.length() + 1; i++)
	{
		if (i == ipAddressString.length() || ipAddressString.at(i) == '.') {
			std::string sub = ipAddressString.substr(preOff, i - preOff);
			preOff = i + 1;
			if (sub == "")
				break;
			int val = std::stoi(sub);
			if (val < 256) {
				ip += (val << 8 * (3 - step));
				step++;
			}
			else
				break;
			if (step == 4)
				break;
		}
	}
	return ip;
}

IpAddress& IpAddress::operator=(const uint32_t& v)
{
	m_ip = v; 
	return *this;
}

IpAddress::operator uint32_t() const
{
	return m_ip;
}

IpAddress::IpAddress(unsigned char p1, unsigned char p2, unsigned char p3, unsigned char p4) :
	m_ip((p1 << 24) + (p2 << 16) + (p3 << 8) + (p4 << 0)) { }

IpAddress::IpAddress(std::string ipString) : m_ip(Parse(ipString)) {}

IpAddress::IpAddress(uint32_t ip) : m_ip(ip) {}
