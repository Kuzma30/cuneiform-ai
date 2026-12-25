/*
 * owned_ptr_vector.h - a vector of pointers that owns its elements.
 *
 * The formatter's object trees (page -> sectors -> columns -> fragments ->
 * strings -> words -> chars) keep children as std::vector<T*> filled with
 * push_back(new T) / insert(..., new T). OwnedPtrVector keeps that syntax
 * (and the vector's iterator types) but deletes the elements in clear()
 * and in its destructor, so the owners need no hand-written cleanup.
 * Elements must not be removed by other means (erase, pop_back, ...).
 */
#ifndef OWNED_PTR_VECTOR_H
#define OWNED_PTR_VECTOR_H

#include <vector>

template <class T>
class OwnedPtrVector : public std::vector<T *>
{
	typedef std::vector<T *> Base;
public:
	OwnedPtrVector() = default;
	OwnedPtrVector(const OwnedPtrVector &) = delete;
	OwnedPtrVector &operator=(const OwnedPtrVector &) = delete;
	~OwnedPtrVector() { destroy(); }

	void clear()
	{
		destroy();
		Base::clear();
	}

	// Hands element i to the caller, who then owns it.
	T *release(size_t i)
	{
		T *p = (*this)[i];
		Base::erase(Base::begin() + i);
		return p;
	}

	// Elements are only ever added; hide the removals that would leak.
	void erase() = delete;
	void pop_back() = delete;
	void resize() = delete;
	void assign() = delete;
	void swap() = delete;

private:
	void destroy()
	{
		for (T *p : *this)
			delete p;
	}
};

#endif
