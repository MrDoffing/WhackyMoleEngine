#pragma once

typedef int InstanceID;

class Identifier 
{
private:
	static int s_idCounter;

	InstanceID m_id;

	static InstanceID CreateID();
protected:
	Identifier();
public:
	InstanceID getID() const;
	bool operator==(const Identifier& other);
	bool operator!=(const Identifier& other);
};

