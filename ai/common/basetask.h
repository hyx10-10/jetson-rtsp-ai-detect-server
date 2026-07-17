#pragma once
 
#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <functional>
 #include <exception>

class TaskStateCancel
{
    // 
};
 
 //异步模式只有任务体知道结束时间
//class TaskStateDone
//{};
 
/*
	注意事项：
	1、所有耗时的代码中（比如循环），可以加入检查点 task_state_check_point，以实现快速响应暂停、停止等操作
	2、任务取消,抛出异常 TaskStateCancel
	3、在多任务场景，实现方应自行管理多个任务之间的状态（比如等待所有任务完成后再退出）
	4、task id 不强制分配，但建议给每个任务分配不同的 id
*/
class BaseTask
{
public:
	virtual void Work(void*) = 0;
 
public:
	void task_state_check_point(void)
	{
		while (m_isPause)
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
 
		if (m_isStop)
		{
			throw new TaskStateCancel();
		}
		 	
	}
 
public:
	void set_task_id(const std::string tid)
	{
		m_taskId = tid;
	}
	
 	void  set_task_index(int index)
    {
        m_task_index = index;
    }
	std::string get_task_id(void)
	{
		return m_taskId;
		// return std::to_string(m_task_index);
	}
 
public:
	void start(bool is_detactch) 
	{
		reset_state();
 
		std::function< void(void*) > thread_proc = std::bind(&BaseTask::Work, this, std::placeholders::_1);
		std::thread t(thread_proc, nullptr);
 
		if (is_detactch)
			t.detach();
		else
			t.join();
	}
 
	void pause() 
	{ 
		if ( m_mutex.try_lock() )
		{
			m_isPause = true;
			m_mutex.unlock();
		}
	}
 
	void resume() 
	{ 
		if ( m_mutex.try_lock() )
		{
			m_isPause = false;
			m_mutex.unlock();
		}
	}
 
	void stop() 
	{ 
		if ( m_mutex.try_lock() )
		{
			m_isPause = false;
			m_isStop = true;
			m_mutex.unlock();
		}
	}
 
public:
	BaseTask() : 
		m_isPause(false), 
		m_isStop(false),
		m_taskId("")
	{}
	
	virtual ~BaseTask() 
	{}
 
private:
	bool m_isPause;
	bool m_isStop;
	int m_task_index;
	std::string m_taskId;
	std::mutex m_mutex;
 
private:
	void reset_state()
	{
		if (m_mutex.try_lock())
		{
			m_isPause = false;
			m_isStop = false;
			m_mutex.unlock();
		}
	}
};