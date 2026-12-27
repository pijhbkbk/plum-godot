func coroutine() -> int:
	@warning_ignore("redundant_await")
	await 0
	return 1

func not_coroutine() -> int:
	return 2

func test():
	var coroutine_result := await coroutine()
	@warning_ignore("redundant_await")
	var synchronous_result := await not_coroutine()
	@warning_ignore("redundant_await")
	var literal_result := await 3
	prints(coroutine_result, synchronous_result, literal_result)
