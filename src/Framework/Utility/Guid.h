#pragma once

#pragma comment(lib,"rpcrt4.lib")

namespace Engine::Util
{
	class Guid
	{
	public:

		Guid()
		{
			NewGuid();
		}

		bool NewGuid()
		{
			RPC_STATUS status = UuidCreate(&m_guid);
			return status == RPC_S_OK || status == RPC_S_UUID_LOCAL_ONLY;
		}

		std::string ToString() const
		{
			RPC_CSTR String = nullptr;
			std::string ret;

			if (UuidToStringA(&m_guid, &String) == RPC_S_OK)
			{
				ret = (char*)String;
				RpcStringFreeA(&String);
			}
			return ret;
		}

		bool FromString(const std::string& strGuid)
		{
			return UuidFromStringA((RPC_CSTR)strGuid.c_str(), &m_guid);
		}

		bool operator==(const Guid& other) const
		{
			return memcmp(&m_guid, &other.m_guid, sizeof(UUID)) == 0;
		}

		bool operator!=(const Guid& other) const
		{
			return !(*this == other);
		}

		bool operator<(const Guid& other) const
		{
			return memcmp(&m_guid, &other.m_guid, sizeof(UUID)) < 0;
		}

	private:
		UUID m_guid = {};
	};
}