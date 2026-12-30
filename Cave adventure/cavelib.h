#pragma once

#ifdef CAVELIB_EXPORTS
#define CAVELIB_API __declspec(dllexport)
#else
#define CAVELIB_API __declspec(dllimport)
#endif

#include <combaseapi.h>
#include <d2d1.h>
#include <random>

#pragma comment(lib, "d2d1.lib")

constexpr float scr_width{ 1000.0f };
constexpr float scr_height{ 800.0f };

constexpr float sky{ 50.0f };
constexpr float ground{ 750.0f };

constexpr D2D1_RECT_F FULL_SCREEN{ 0, 0, scr_width, scr_height };
constexpr D2D1_RECT_F GAME_SCREEN{ 0, sky, scr_width, ground };

constexpr int ERR_PTR{ 6001 };
constexpr int ERR_PARAM{ 6002 };
constexpr int ERR_INDEX{ 6003 };
constexpr int ERR_ITERATOR{ 6004 };
constexpr int ERR_UNK{ 6005 };

constexpr float nature_speed{ 1.0f };

enum class dirs { stop = 0, left = 1, right = 2, up = 3, down = 4, up_left = 5, up_right = 6, down_left = 7, down_right = 8 };
enum class assets { armor = 0, gun = 1, points = 2, life = 3 };
enum class evils { small_fighter = 0, fighter = 1, cruiser = 2, boss1 = 3, boss2 = 4 };
enum class fields { cave1 = 0, cave2 = 1, cave3 = 2, silver_stalactyte = 3, gold_stalactyte = 4, 
	silver_stalagmyte = 5, gold_stalagmyte = 6, intro = 7, pause = 8 };
enum class actions { stop = 0, move = 1, patrol = 2, attack = 3 };

namespace cave
{
	class CAVELIB_API EXCEPTION
	{
	private:
		int error{ ERR_UNK };

	public:
		EXCEPTION(int what_happened = ERR_UNK);

		const wchar_t* eGet() const;
	};

	class CAVELIB_API RANDIT
	{
	private:
		std::mt19937* twister{ nullptr };

	public:

		RANDIT();
		~RANDIT();

		int operator() (int min, int max);
		float operator() (float min, float max);
	};

	template <typename T> class BAG
	{
	private:
		T* mPtr{ nullptr };
		size_t max_size{ 1 };
		size_t next_pos{ 0 };

	public:
		BAG()
		{
			mPtr = reinterpret_cast<T*>(CoTaskMemAlloc(max_size * sizeof(T)));

			if (!mPtr)throw EXCEPTION();
			else memset(mPtr, 0, max_size * sizeof(T));
		}
		BAG(size_t lenght)
		{
			if (lenght < 0)throw EXCEPTION(ERR_PARAM);
			else if (lenght != 0)max_size = lenght;

			mPtr = reinterpret_cast<T*>(CoTaskMemAlloc(max_size * sizeof(T)));

			if (!mPtr)throw EXCEPTION();
			else memset(mPtr, 0, max_size * sizeof(T));
		}
		BAG(BAG<T>& other)
		{
			if (other.mPtr == nullptr)throw EXCEPTION(ERR_PARAM);
			else
			{
				if (mPtr == other.mPtr)throw EXCEPTION(ERR_PARAM);
				else
				{
					max_size = other.max_size;
					next_pos = other.next_pos;
					mPtr = reinterpret_cast<T*>(CoTaskMemAlloc(max_size * sizeof(T)));
				
					if (!mPtr)throw EXCEPTION();
					else if (!other.empty())
						for (size_t count = 0; count < next_pos; ++count)mPtr[count] = other.mPtr[count];
				}
			}
		}
		BAG(BAG<T>&& other)
		{
			if (!other.mPtr)throw EXCEPTION(ERR_PARAM);
			else
			{
				if (mPtr != other.mPtr)
				{
					max_size = other.max_size;
					next_pos = other.next_pos;

					mPtr = other.mPtr;
					other.mPtr = nullptr;
				}
			}
		}

		~BAG()
		{
			CoTaskMemFree(mPtr);
		}

		bool empty() const
		{
			return (next_pos == 0);
		}
		size_t size() const
		{
			return next_pos;
		}
		size_t capacity() const
		{
			return max_size;
		}

		void clear()
		{
			CoTaskMemFree(mPtr);

			max_size = 1;
			next_pos = 0;

			mPtr = reinterpret_cast<T*>(CoTaskMemAlloc(max_size * sizeof(T)));
		
			if (!mPtr)throw EXCEPTION();
		}

		BAG<T>& operator= (BAG<T>& other)
		{
			if (other.mPtr == nullptr)throw EXCEPTION(ERR_PARAM);
			else
			{
				if (mPtr == other.mPtr)return (*this);
				else
				{
					CoTaskMemFree(mPtr);
					max_size = other.max_size;
					next_pos = other.next_pos;
					mPtr = reinterpret_cast<T*>(CoTaskMemAlloc(max_size * sizeof(T)));

					if (!mPtr)throw EXCEPTION();
					else if (!other.empty())
						for (size_t count = 0; count < next_pos; ++count)mPtr[count] = other.mPtr[count];
				}
			}

			return (*this);
		}
		BAG<T>&& operator=(BAG<T>&& other)
		{
			if (!other.mPtr)throw EXCEPTION(ERR_PARAM);
			else
			{
				if (mPtr != other.mPtr)
				{
					CoTaskMemFree(mPtr);

					max_size = other.max_size;
					next_pos = other.next_pos;

					mPtr = other.mPtr;
					other.mPtr = nullptr;
				}
			}
		
			return (*this);
		}

		T& operator[] (size_t index)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else if (index >= next_pos)throw EXCEPTION(ERR_INDEX);

			return mPtr[index];
		}

		T& front()
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			if (empty())throw EXCEPTION(ERR_INDEX);

			return *mPtr;
		}
		T& back()
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			if (empty())throw EXCEPTION(ERR_INDEX);

			return mPtr[next_pos-1];
		}

		void push_back(T element)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (next_pos + 1 <= max_size)
				{
					mPtr[next_pos] = element;
					++next_pos;
				}
				else
				{
					++max_size;

					T* temp{ reinterpret_cast<T*>(CoTaskMemRealloc(mPtr, max_size * sizeof(T))) };
					
					if (!temp)throw EXCEPTION();
					else
					{
						mPtr = temp;
						temp = nullptr;

						mPtr[next_pos] = element;
						++next_pos;
					}
				}
			}
		}
		void push_back(T* element)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (next_pos + 1 <= max_size)
				{
					mPtr[next_pos] = *element;
					++next_pos;
				}
				else
				{
					++max_size;

					T* temp{ reinterpret_cast<T*>(CoTaskMemRealloc(mPtr, max_size * sizeof(T))) };

					if (!temp)throw EXCEPTION();
					else
					{
						mPtr = temp;
						temp = nullptr;

						mPtr[next_pos] = *element;
						++next_pos;
					}
				}
			}
		}

		void push_front(T element)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (next_pos + 1 <= max_size)
				{
					for (size_t count = next_pos; count > 0; --count)mPtr[count] = mPtr[count - 1];

					*mPtr = element;

					++next_pos;
				}
				else
				{
					++max_size;

					T* temp{ reinterpret_cast<T*>(CoTaskMemRealloc(mPtr, max_size * sizeof(T))) };

					if (!temp)throw EXCEPTION();
					else
					{
						mPtr = temp;
						temp = nullptr;

						for (size_t count = next_pos; count > 0; --count)mPtr[count] = mPtr[count - 1];

						*mPtr = element;

						++next_pos;
					}
				}
			}
		}
		void push_front(T* element)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (next_pos + 1 <= max_size)
				{
					for (size_t count = next_pos; count > 0; --count)mPtr[count] = mPtr[count - 1];

					*mPtr = *element;

					++next_pos;
				}
				else
				{
					++max_size;

					T* temp{ reinterpret_cast<T*>(CoTaskMemRealloc(mPtr, max_size * sizeof(T))) };

					if (!temp)throw EXCEPTION();
					else
					{
						mPtr = temp;
						temp = nullptr;

						for (size_t count = next_pos; count > 0; --count)mPtr[count] = mPtr[count - 1];

						*mPtr = *element;

						++next_pos;
					}
				}
			}
		}

		void insert(T element, size_t index)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (index > next_pos)throw EXCEPTION(ERR_INDEX);
				else
				{
					if (next_pos + 1 <= max_size)
					{
						for (size_t count = next_pos; count > index; --count)mPtr[count] = mPtr[count - 1];

						mPtr[index] = element;

						++next_pos;
					}
					else
					{
						++max_size;

						T* temp{ reinterpret_cast<T*>(CoTaskMemRealloc(mPtr, max_size * sizeof(T))) };

						if (!temp)throw EXCEPTION();
						else
						{
							mPtr = temp;
							temp = nullptr;

							for (size_t count = next_pos; count > index; --count)mPtr[count] = mPtr[count - 1];

							mPtr[index] = element;

							++next_pos;
						}
					}
				}
			}
		}
		void insert(T* element, size_t index)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (index > next_pos)throw EXCEPTION(ERR_INDEX);
				else
				{
					if (next_pos + 1 <= max_size)
					{
						for (size_t count = next_pos; count > index; --count)mPtr[count] = mPtr[count - 1];

						mPtr[index] = *element;

						++next_pos;
					}
					else
					{
						++max_size;

						T* temp{ reinterpret_cast<T*>(CoTaskMemRealloc(mPtr, max_size * sizeof(T))) };

						if (!temp)throw EXCEPTION();
						else
						{
							mPtr = temp;
							temp = nullptr;

							for (size_t count = next_pos; count > index; --count)mPtr[count] = mPtr[count - 1];

							mPtr[index] = *element;

							++next_pos;
						}
					}
				}
			}
		}

		void erase(size_t index)
		{
			if (!mPtr)throw EXCEPTION(ERR_PTR);
			else
			{
				if (index >= next_pos)throw EXCEPTION(ERR_INDEX);

				if (size() == 1)clear();
				else
				{
					for (size_t count = index; count < next_pos - 1; ++count)mPtr[count] = mPtr[count + 1];
					--next_pos;
				}
			}
		}

		class iterator
		{
		private:
			T* it_ptr = nullptr;
			T* container_ptr{ nullptr };
			size_t container_size{ 1 };

		public:
			friend class BAG<T>;

			using iterator_category = std::contiguous_iterator_tag;
			using difference_type = ptrdiff_t;
			using value_type = T;
			using pointer = T*;
			using reference = T&;

			iterator(T* init_pointer, BAG<T>& init_bag)
			{
				it_ptr = init_pointer;

				container_ptr = init_bag.mPtr;

				container_size = init_bag.next_pos;
			}

			iterator& operator++()
			{
				if (it_ptr >= container_ptr + container_size)throw EXCEPTION(ERR_ITERATOR);

				++it_ptr;
				return (*this);
			}
			iterator operator++(int)
			{
				iterator temp{ (*this) };

				++(*this);

				return temp;
			}

			iterator& operator--()
			{
				if (it_ptr <= container_ptr)throw EXCEPTION(ERR_ITERATOR);

				--it_ptr;
				return (*this);
			}
			iterator operator--(int)
			{
				iterator temp{ (*this) };

				--(*this);

				return temp;
			}

			iterator& operator+ (size_t index)
			{
				if (it_ptr >= container_ptr + container_size)throw EXCEPTION(ERR_ITERATOR);

				it_ptr += index;

				return (*this);
			}
			iterator& operator+= (size_t index)
			{
				if (it_ptr >= container_ptr + container_size)throw EXCEPTION(ERR_ITERATOR);

				it_ptr += index;

				return (*this);
			}

			iterator& operator- (size_t index)
			{
				if (it_ptr <= container_ptr)throw EXCEPTION(ERR_ITERATOR);

				it_ptr -= index;

				return (*this);
			}
			iterator& operator-= (size_t index)
			{
				if (it_ptr <= container_ptr)throw EXCEPTION(ERR_ITERATOR);

				it_ptr -= index;

				return (*this);
			}

			pointer operator-> ()
			{
				return it_ptr;
			}
			reference operator* ()
			{
				return *it_ptr;
			}

			friend bool operator> (const iterator& first, const iterator& second)
			{
				return(first.it_ptr > second.it_ptr);
			}
			friend bool operator>= (const iterator& first, const iterator& second)
			{
				return(first.it_ptr >= second.it_ptr);
			}

			friend bool operator< (const iterator& first, const iterator& second)
			{
				return(first.it_ptr < second.it_ptr);
			}
			friend bool operator<= (const iterator& first, const iterator& second)
			{
				return(first.it_ptr <= second.it_ptr);
			}

			friend bool operator== (const iterator& first, const iterator& second)
			{
				return(first.it_ptr == second.it_ptr);
			}
			friend bool operator!= (const iterator& first, const iterator& second)
			{
				return(first.it_ptr != second.it_ptr);
			}
		};

		iterator begin()
		{
			return iterator(mPtr, (*this));
		}
		iterator end()
		{
			return iterator(mPtr + next_pos, (*this));
		}

		void erase(iterator which_element)
		{
			for (size_t count = 0; count < next_pos; ++count)
			{
				if (mPtr + count == which_element.it_ptr)
				{
					erase(count);
					return;
				}
			}

			throw EXCEPTION(ERR_ITERATOR);
		}
	};

	class CAVELIB_API ASSET
	{
	private:
		float opacity{ 1.0f };
		int delay = 30;
		int max_delay = delay;
		bool active{ true };

		ASSET(assets _type, float _sx, float _sy);

	public:
		assets type{ assets::points };
		D2D1_RECT_F rect{};

		float get_opacity();
		bool is_active() const;
		void set_inactive();

		void Release();

		static ASSET* create(assets type, float sx, float sy);
	};

	class CAVELIB_API PROTON
	{
	protected:
		float _width{ 1.0f };
		float _height{ 1.0f };

		float move_sx{ 0 };
		float move_sy{ 0 };
		float move_ex{ 0 };
		float move_ey{ 0 };

		float path_vector_delta_x{ 0 };
		float path_vector_delta_y{ 0 };

		float move_angle{ 0 };

	public:
		D2D1_POINT_2F start{};
		D2D1_POINT_2F center{};
		D2D1_POINT_2F end{};
		D2D1_RECT_F rect{};
		
		float x_rad{};
		float y_rad{};

		PROTON();
		PROTON(float first_x, float first_y);
		PROTON(float first_x, float first_y, float width, float height);
		PROTON(D2D1_POINT_2F init_point, float width, float height);

		virtual ~PROTON() {};

		void set_edges();
		void new_dims(float new_x, float new_y);

		void set_width(float new_width);
		void set_height(float new_height);

		float get_width() const;
		float get_height() const;
		float get_move_angle() const;

		void set_path(float target_x, float target_y);
		void set_move_angle();
	};

	class CAVELIB_API SHOT :public PROTON
	{
	private:
		float speed{ 8.0f };

		SHOT(float _sx, float _sy, float _ex, float _ey, int _init_damage);

	public:
		int damage{ 0 };

		void Release();

		bool move(float gear);

		static SHOT* create(float sx, float sy, float ex, float ey, int init_damage);
	};

	class CAVELIB_API FIELD :public PROTON
	{
	private:
		int frame{ 0 };
		int max_frames{ 0 };
		int frame_delay{ 0 };
		int max_frame_delay{ 0 };
		
		FIELD(fields _what_type, float _sx, float _sy);

	public:
		fields type{ fields::cave1 };

		int get_frame();
		
		void Release();

		bool move(float gear, dirs to_where);

		static FIELD* create(fields what_type, float sx, float sy);
	};

	class CAVELIB_API HERO :public PROTON
	{
	private:
		float speed{ 1.5f };

		int frame{ 0 };
		int max_frames{ 60 };
		int frame_delay{ 1 };
		int max_frame_delay{ 1 };

		HERO(float _sx, float _sy);

	public:
		float shoot_target_x = 0;
		float shoot_target_y = 0;
		float shoot_distance_x{ 0 };
		float shoot_distance_y{ 0 };

		int lifes{ 150 };
		int damage{ 30 };
		int armor{ 0 };

		bool moving{ false };

		int get_frame();

		void move(float gear);

		float get_move_ex() const;
		float get_move_ey() const;

		
		void Release();

		static HERO* create(float sx, float sy);
	};

	class CAVELIB_API EVIL :public PROTON
	{
	private:
		float speed{ 0.5f };

		int frame{ 0 };
		int max_frames{ 0 };
		int frame_delay{ 0 };
		int max_frame_delay{ 0 };

		int attack_delay{};
		int max_attack_delay{};

		int max_lifes{ 0 };

		EVIL(evils _what_type, float _sx, float _sy);

	public:
		evils type{ evils::small_fighter };
		actions action{ actions::patrol };
		dirs dir = dirs::stop;

		int damage{ 0 };
		int armor{ 0 };
		int lifes{ 0 };

		void move(float gear);

		int get_frame();
		int attack();

		float get_move_ex() const;
		float get_move_ey() const;

		int get_max_lifes() const;

		void Release();
	
		static EVIL* create(evils what_type, float sx, float sy);
	};

// FUNCTIONS **********************************

	bool CAVELIB_API Intersect(D2D1_RECT_F first, D2D1_RECT_F second);

	float CAVELIB_API Distance(D2D1_POINT_2F first, D2D1_POINT_2F second);

	void CAVELIB_API Sort(BAG<D2D1_RECT_F>& bag, D2D1_POINT_2F ref);

	D2D1_POINT_2F CAVELIB_API AvoidObstacle(D2D1_POINT_2F obstacle_center, D2D1_POINT_2F evil_center);

	void CAVELIB_API AINextMove(EVIL*& evil, BAG<D2D1_RECT_F>& assets, BAG<D2D1_RECT_F>& obstacles, D2D1_POINT_2F hero_center);
}