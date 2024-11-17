#pragma once
typedef int EventID;

class Event
{
private:
	static int s_idCounter;
protected:
	static EventID CreateID();
public:
	virtual EventID getID() const = 0;
};
