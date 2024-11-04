#pragma once

typedef void* ResourcePtr;

class I_Resource {
public:
	virtual ResourcePtr get() = 0;
	virtual ResourcePtr get() const = 0;
	virtual bool isLoaded() const = 0;
	virtual time_t getAge() const = 0;
	virtual std::string getPath() const = 0;
};

class I_ResourceRepository {
public:
	virtual time_t readAgeOfFile(std::string path) const = 0;

	virtual ResourcePtr loadResource(std::string path) = 0;

	virtual std::string getResourceName() const = 0;

	/* Set base path of resource */
	virtual void setPath(std::string path) = 0;
	virtual std::string getPath() const = 0;

	/* Update repository. Checks age of resources and reads resources if updated. */
	virtual bool update(double dt) = 0;

	/* Get resource as reference */
	virtual I_Resource* get(std::string filename, bool asynchronous = true) = 0;

	virtual I_Resource* create(std::string name, const ResourcePtr data) = 0;
};

template<typename STRUCT>
class Resource {
private:
	I_Resource* m_ptr = nullptr;

public:
	STRUCT& get() { return *static_cast<STRUCT*>(m_ptr->get()); }
	STRUCT& get() const { return *static_cast<STRUCT*>(m_ptr->get()); }
	bool isLoaded() const { return m_ptr && m_ptr->isLoaded(); }
	time_t getAge() const { return m_ptr->getAge(); }
	std::string getPath() const { return m_ptr->getPath(); }

	Resource(I_Resource* ptr) : m_ptr(ptr) {}
	Resource() {}
};

template<typename STRUCT>
class Repository {
private:
	I_ResourceRepository* m_ptr = nullptr;

public:
	time_t readAgeOfFile(std::string path) const { return m_ptr->readAgeOfFile(path); }

	std::string getPath() const { return m_ptr->getPath(); }

	std::string getResourceName() const { return m_ptr->getResourceName(); }

	/* Update repository. Checks age of resources and reads resources if updated. */
	bool update(double dt) { return m_ptr->update(dt); }

	Resource<STRUCT> get(std::string filename, bool asynchronous = false) { 
		return Resource<STRUCT>(m_ptr->get(filename, asynchronous));
	}

	Resource<STRUCT> create(std::string name, const ResourcePtr data) {
		return Resource<STRUCT>(m_ptr->create(name, data));
	}

	Repository(I_ResourceRepository* ptr) : m_ptr(ptr) {}
	Repository() {}
};