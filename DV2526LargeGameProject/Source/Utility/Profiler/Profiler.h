#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <list>
#include <Windows.h>

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "imgui_stdlib.h"

using namespace std;

class Profiler {
private:
	class Recording {
	private:
		size_t m_count = 0;
		LONGLONG m_accumulation = 0;

		string m_identifier;
		LONGLONG m_elapsed; // average elapsed time

	public:
		string getID() const { return m_identifier; }
		LONGLONG getElapsedMicroseconds() const { return m_elapsed; }
		LONGLONG getElapsedMilliseconds() const { return m_elapsed / 1000; }
		string toString() {
			LONGLONG t = m_elapsed;
			if (t < 1000) {
				return to_string(t) + " mus";
			}
			else if (t < 1000000) {
				LONGLONG ms = t / 1000, msRest = t / 10 - ms * 100;
				return to_string(ms) + "." + to_string(msRest) + " ms";
			}
			else {
				LONGLONG s = t / 1000000, sRest = t / 10000 - s * 100;
				return to_string(s) + "." + to_string(sRest) + " s";
			}
		}
		void append(LONGLONG elapsed) {
			m_accumulation += elapsed;
			m_count++;
		}
		void refresh() {
			if (m_count > 0) {
				m_elapsed = m_accumulation / m_count;
				m_accumulation = 0;
				m_count = 0;
			}
		}
		Recording(string identifier, LONGLONG elapsed) {
			m_identifier = identifier, m_elapsed = elapsed;
		}
	};
	class TimeSample {
	private:
		LARGE_INTEGER m_begin, m_end;
		LONGLONG m_elapsed;
		LONGLONG m_accumulation = 0;
	};
	class RecordingCollection : public Recording {
	private:
		vector<RecordingCollection> m_recordings;

	public:
		void clear() { m_recordings.clear(); }
		void add(vector<string>& path, const Recording& recording) {
			if (path.size() == 0) {
				for (size_t i = 0; i < m_recordings.size(); i++) {
					if (m_recordings[i].getID() == recording.getID()) {
						m_recordings[i].append(recording.getElapsedMicroseconds());
						return;
					}
				}
				m_recordings.push_back(RecordingCollection(recording));
			}
			else {
				for (size_t i = 0; i < m_recordings.size(); i++) {
					if (m_recordings[i].getID() == path.back()) {
						path.pop_back();
						m_recordings[i].add(path, recording);
						break;
					}
				}
			}
		}
		void refresh() {
			Recording::refresh();
			for (size_t i = 0; i < m_recordings.size(); i++)
				m_recordings[i].refresh();
		}
		void imgui_profile() {
			ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_None;
			if (m_recordings.size() == 0)
				flags |= ImGuiTreeNodeFlags_Leaf;
			string str = "";
			str += getID() + "(" + toString() + ")";
			if (ImGui::TreeNodeEx(this, flags, str.c_str())) {
				for (size_t i = 0; i < m_recordings.size(); i++)
					m_recordings[i].imgui_profile();
				ImGui::TreePop();
			}
		}
		RecordingCollection(string identifier) : Recording(identifier, 0) {}
		RecordingCollection(const Recording& recording) : Recording(recording) {}
	};

	struct TimeStamp {
		string m_identifier;
		LARGE_INTEGER m_stamp;
		void queryTime() { QueryPerformanceCounter(&m_stamp); }
		LONGLONG getElapsedMicroseconds(LARGE_INTEGER frequency) {
			LARGE_INTEGER end;
			QueryPerformanceCounter(&end);
			LONGLONG elapsedMicro = (end.QuadPart - m_stamp.QuadPart) * 1000000;
			return elapsedMicro / frequency.QuadPart;
		}
		Recording record(LARGE_INTEGER frequency) {
			return Recording(m_identifier, getElapsedMicroseconds(frequency));
		}
		TimeStamp(string identifier = "") { m_identifier = identifier; }
	};

	static Profiler m_this;

	const double TIME_REFRESH = 1.; // refresh every second
	double m_time = 0.;

	LARGE_INTEGER m_frequency;
	list<TimeStamp> m_queue;

	RecordingCollection m_collection = RecordingCollection("PROGRAM");

	vector<string> getPathFromQueue();

	Profiler();

public:
	static Profiler* getInstance();

	static void start(string identifier);
	static void stop();

	void update(double dt);

	void imgui_profile();
};
