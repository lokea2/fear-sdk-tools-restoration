// Havok (third-party physics library): the byte stream the MOPP code is
// written to, back to front.
#include "mopp_compiler_parts.h"
#include "hkString.h"

// @retail 0x1006fef0
mopp_code_writer::mopp_code_writer(long initial_capacity)
	: hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED)
{
	data = (unsigned char *)hkMemoryInstance->allocate(initial_capacity, 0x23);
	capacity = initial_capacity;
	count = 0;
}

// @retail 0x1006ff20
void mopp_code_writer::grow()
{
	long size = capacity * 2;
	unsigned char *larger = (unsigned char *)hkMemoryInstance->allocate(size, 0x23);
	hkString::memCpy(larger + capacity, data, capacity);
	capacity *= 2;
	hkMemoryInstance->deallocate(data);
	data = larger;
}

// @retail 0x1006ff70
void *mopp_code_writer::detach_code()
{
	long size = count;
	unsigned char *code = (unsigned char *)hkMemoryInstance->allocate(size, 0x23);
	hkString::memCpy(code, data + capacity - count, size);
	hkMemoryInstance->deallocate(data);
	capacity = size;
	count = 0;
	return code;
}

// @retail 0x1006ffc0
void mopp_code_writer::write_byte(int value)
{
	data[capacity - count - 1] = (unsigned char)value;
	if (++count >= capacity)
	{
		grow();
	}
}

// @retail 0x1006fff0
void mopp_code_writer::write_op(int op, int argument)
{
	write_byte(op + argument);
}

// @retail 0x10070020
void mopp_code_writer::write_op8(int op, int value)
{
	write_byte(value);
	write_byte(op);
}

// @retail 0x10070080
void mopp_code_writer::write_op16(int op, int value)
{
	write_byte(value);
	write_byte(value >> 8);
	write_byte(op);
}

// @retail 0x10070110
void mopp_code_writer::write_op_int24(int op, int value)
{
	write_byte(value);
	write_byte(value >> 8);
	write_byte(value >> 16);
	write_byte(op);
}

// @retail 0x100701d0
void mopp_code_writer::write_int24(int value)
{
	write_byte(value);
	write_byte(value >> 8);
	write_byte(value >> 16);
}

// @retail 0x10070260
void mopp_code_writer::write_op24(int op, unsigned int value)
{
	write_byte(value);
	write_byte(value >> 8);
	write_byte(value >> 16);
	write_byte(value >> 24);
	write_byte(op);
}
