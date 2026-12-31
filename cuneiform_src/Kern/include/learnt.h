#ifndef LEARNT_H
#define LEARNT_H

#include <string.h>
#include <type_traits>
#include <vector>

// What a module learnt from a page, as bytes: another thread reads lines of the
// page with it (RSTR_SaveLearnt, puma/c/pass2lines.cpp). A module writes one
// function that gives each variable to its argument, and runs it with a
// LearntSaver in the thread that learnt, with a LearntLoader in the other.
class LearntSaver
{
public:
	explicit LearntSaver(std::vector<unsigned char> &bytes) : bytes_(bytes) {}
	template<class T> void operator()(T &value) { raw(&value, sizeof(T)); static_assert(std::is_trivially_copyable<T>::value, ""); }
	void raw(void *p, size_t n)
	{
		if(n > 0)
			bytes_.insert(bytes_.end(), (unsigned char *)p, (unsigned char *)p + n);
	}
private:
	std::vector<unsigned char> &bytes_;
};

class LearntLoader
{
public:
	LearntLoader(const unsigned char *&at, const unsigned char *end) : at_(at), end_(end) {}
	template<class T> void operator()(T &value) { raw(&value, sizeof(T)); static_assert(std::is_trivially_copyable<T>::value, ""); }
	void raw(void *p, size_t n)
	{
		if(!ok_ || (size_t)(end_ - at_) < n)
		{
			ok_ = false;
			return;
		}
		if(n > 0)
			memcpy(p, at_, n);
		at_ += n;
	}
	bool ok() const { return ok_; }
private:
	const unsigned char *&at_, *end_;
	bool ok_ = true;
};

#endif
