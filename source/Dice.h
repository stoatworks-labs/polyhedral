#pragma once

#include "Controls.h"
#include "Geometry.h"
#include "Labels.h"
#include "Picture.h"
#include "Roll.h"
#include "Scene.h"
#include "Typeface.h"

#include <FFGLSDK.h>

// After FFGLSDK.h, which is where FFUInt32 comes from.
#include "StoatworksAboutParams.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace dice
{
/**
    The planner's one worker thread: started by the first roll that is planned
    off the render thread (never by the constructor), it lives as long as the
    plugin and is joined by its destructor.

    Up to 0.1.0 every Roll started a thread of its own (std::async), and a
    press while a throw was still being planned left the old one running to
    its next cancellation poll beside the new one: a thread per press, and
    thread creation -- which can throw into the host's render call -- on every
    one. Now there is one, and one job slot: a new request takes the place of
    one still queued and cancels the one being planned, whose plan is then
    dropped. The render thread never waits on it; it takes a finished plan when
    there is one.
*/
class PlanWorker
{
public:
	PlanWorker() = default;
	~PlanWorker();
	PlanWorker( const PlanWorker& )            = delete;
	PlanWorker& operator=( const PlanWorker& ) = delete;

	/// Plan `request` on the worker, starting it if this is the first. Returns
	/// the job's ticket, or 0 if there is no worker (the thread would not
	/// start): plan on the caller's thread instead.
	uint64_t Submit( const roll::Request& request );
	/// Drop whatever is queued or being planned.
	void Cancel();
	/// The plan for `ticket`, if it has finished. Never waits for one.
	bool Take( uint64_t ticket, roll::Plan& out );
	/// Cancel, stop and join. Safe to call more than once.
	void Stop();

	int ThreadsStarted() const
	{
		return threadsStarted;
	}

private:
	void Run();

	std::mutex mutex;
	std::condition_variable wake;
	std::thread thread;
	std::atomic< bool > cancel { false };///< the job being planned: give up
	bool stopping        = false;
	bool queued          = false;
	roll::Request request;
	uint64_t queuedTicket = 0, nextTicket = 0;
	bool done            = false;
	uint64_t doneTicket  = 0;
	roll::Plan result;
	int threadsStarted = 0;
};

/**
    The plugin: the source (dice on a table, or on nothing) and, with
    `isEffect`, the Over effect (the same, over the clip, which can also be the
    faces' texture). One class, two registrations.
*/
class DicePlugin : public CFFGLPlugin
{
public:
	explicit DicePlugin( bool isEffect );
	~DicePlugin() override;

	FFResult InitGL( const FFGLViewportStruct* viewport ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* input ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;
	char* GetTextParameter( unsigned int index ) override;
	/// LOAD-BEARING: the base class's stub fails, and a failed default deletes
	/// the instance -- so without this no real host can load the plugin.
	FFResult SetTextParameter( unsigned int index, const char* value ) override;
	FFResult SetTime( double time ) override;

	bool IsEffect() const
	{
		return isEffect;
	}
	unsigned int ParamCount() const
	{
		return isEffect ? PT_COUNT_ALL : PT_SOURCE_COUNT;
	}

	//-------------------------------------------------------------------
	// For the harness. Nothing in the plugin's own operation calls these.
	//-------------------------------------------------------------------
	/// Plan on the render thread, so a roll starts on the frame it is asked
	/// for and every run is the same run.
	void SetSynchronousForTest( bool on )
	{
		synchronous = on;
	}
	void SetClockScaleForTest( double scale )
	{
		clockScale = scale;
	}
	/// Drive the wall clock the unit vote and the fallback read, in seconds
	/// (negative: the real one), so a harness can send milliseconds as Resolume
	/// does and have them voted on deterministically.
	void SetWallClockForTest( double seconds )
	{
		wallOverride = seconds;
	}
	double ClockScale() const
	{
		return clockScale;
	}
	/// Draws taken as the last instant drawn again (preview, output, thumbnails).
	int RepeatDrawsForTest() const
	{
		return repeatDraws;
	}
	/// The negative controls' wrong models, copied into every request.
	roll::Request& TestFlags()
	{
		return testFlags;
	}
	/// Draw dice as flat white and the table as nothing: silhouettes only.
	void SetFlatForTest( bool on )
	{
		flat = on;
	}
	/// Show this plan from now on, as if it had just been planned.
	void AdoptPlanForTest( const roll::Plan& plan );
	const roll::Plan& CurrentPlan() const
	{
		return plan;
	}
	double PlaybackSeconds() const
	{
		return clock - rollStart;
	}
	const Camera& CurrentCamera() const
	{
		return camera;
	}
	const roll::Arena& CurrentArena() const
	{
		return arena;
	}
	const DigitAtlas& CurrentAtlas() const
	{
		return atlas;
	}
	const std::vector< SlotLayout >& Layouts( int part ) const
	{
		return layouts[ part & 1 ];
	}
	int RollsStarted() const
	{
		return rollsStarted;
	}
	/// Threads the planner has started: one at most, and none before a roll.
	int PlannerThreadsForTest() const
	{
		return worker.ThreadsStarted();
	}
	/// A throw asked for and not yet showing (planning on the worker).
	bool PlanPendingForTest() const
	{
		return pendingTicket != 0;
	}
	geo::DieType Die() const;
	int Count() const;
	/// Lay out a candidate number in a slot exactly as the plugin would.
	SlotLayout LayoutCandidate( const geo::Slot& slot, const std::string& text, int value, bool marked ) const;
	std::string FontFamily() const;
	const Picture& CurrentPicture() const
	{
		return picture;
	}
	/// Upload the data texture now and read it back (`ditest --data`).
	std::vector< float > DataForTest() const
	{
		return data;
	}
	GLuint DataTextureForTest() const
	{
		return dataTexture;
	}
	/// The camera and the arena for a frame of this size, without GL.
	void UpdateViewForTest( int width, int height )
	{
		BuildCamera( width, height );
	}
	/// The request the next roll would make, as it would make it.
	roll::Request RequestForTest() const
	{
		return MakeRequest();
	}

private:
	bool IsRepeatDraw( double wallNow );
	void UpdateClock( double wallNow );
	void Tick( double dt );
	roll::Request MakeRequest() const;
	void StartRoll();
	void Relayout();
	void ResolveFont();
	void BuildData();
	void UploadAtlas();
	void UploadPicture();
	void BuildCamera( int width, int height );
	void AdoptPlan( roll::Plan&& next );

	const bool isEffect;
	float params[ PT_COUNT_ALL ] = {};

	ffglex::FFGLShader shader;
	ffglex::FFGLScreenQuad quad;
	GLuint dataTexture = 0, atlasTexture = 0, pictureTexture = 0, blankTexture = 0;

	//Time. Resolume has sent both seconds and milliseconds (see boreal).
	double hostTime = -1.0, lastRawTime = -1.0, lastWallTime = -1.0, wallStart = -1.0;
	double clockScale = 0.0;
	int secondsVotes = 0, millisVotes = 0;
	double now = 0.0, lastNow = -1.0;
	double wallOverride = -1.0;
	int repeatRun = 0, repeatDraws = 0;
	bool counted = false;///< a draw has been counted (not taken as a repeat) yet
	double clock = 0.0;///< seconds of plugin time, monotonic, frame-relative

	//Rolling.
	roll::Plan plan;
	double rollStart        = 0.0;
	double lastRollRequest  = -1e30;
	uint32_t rollIndex      = 0;
	int rollPresses         = 0;
	bool rollHeld           = false;
	bool autoWas            = false;
	int rollsStarted        = 0;
	bool synchronous        = false;
	bool laidOut            = false;
	int layoutDie = -1, layoutCount = -1;
	float layoutResult = -1.0f, layoutTotal = -1.0f, layoutSeed = -1.0f;///< what the resting layout shows
	PlanWorker worker;
	uint64_t pendingTicket = 0;///< the worker's job whose plan is wanted next; 0 for none
	roll::Request testFlags;
	bool flat = false;

	//The view and the walls it implies.
	Camera camera;
	roll::Arena arena;
	int lastWidth = 0, lastHeight = 0;

	//Numbers.
	Typeface typeface;
	DigitAtlas atlas;
	std::vector< SlotLayout > layouts[ 2 ];
	std::vector< float > data;
	bool fontDirty = true, dataDirty = true, atlasUploadDirty = true;
	bool fontIndexMoved = false, fontNameSet = false;
	std::string fontFilePath, fontName, resolvedFamily;

	//The Texture File.
	std::string pictureFilePath, loadedPicturePath;
	Picture picture;
	bool pictureDirty = false;

	mutable std::mutex textMutex;
	char textReturn[ 1024 ] = {};
};

} // namespace dice
