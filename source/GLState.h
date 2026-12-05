#pragma once

#include <FFGLSDK.h>

namespace lithophane
{
/**
    The GL state this plugin changes, captured so it can be put back.

    radar's, which is vectrix's, which lifted it from `resolume-scopes`' `Scopes.cpp`
    unchanged, because the requirement is unchanged: FFGL requires the context to be returned in a
    default state, and Resolume renders the rest of the composition with
    whatever it finds. A plugin that leaves additive blending on is a plugin
    that makes the *next* effect in the chain look broken, which is where the
    bug report will come from.

    `ScopedGLState` is the only addition. The renderer has several early
    returns -- a buffer that would not allocate, a shader that did not compile,
    a sample count of one -- and every one of them has to put the state back.
    Doing that by hand at each `return` is how one of them ends up missing it.
*/
struct SavedGLState
{
	/// Texture units saved and put back: the clip, the carve, the table and
	/// the eight groups (Lithophane.cpp's kUnitsUsed, static_asserted there).
	static constexpr int kUnits = 11;

	GLint viewport[ 4 ];
	GLint program;
	GLint drawFramebuffer;
	GLint readFramebuffer;
	GLint renderbuffer;
	GLint texture2D[ kUnits ];
	GLint blendEquationRGB;
	GLint blendEquationAlpha;
	GLint packBuffer;
	GLint packAlignment;
	GLint packRowLength;
	GLint packSkipPixels;
	GLint packSkipRows;
	GLboolean blend;
	GLint blendSrcRGB;
	GLint blendDstRGB;
	GLint blendSrcAlpha;
	GLint blendDstAlpha;
	GLboolean programPointSize;
	GLfloat clearColour[ 4 ];
	GLboolean depthTest;
	GLboolean cullFace;
	GLboolean scissorTest;
	GLint vertexArray;
	GLint arrayBuffer;
	GLint activeTexture;
	GLboolean colourMask[ 4 ];
	GLint unpackBuffer;
	GLint unpackAlignment;
	GLint unpackRowLength;
	GLint unpackSkipPixels;
	GLint unpackSkipRows;

	void Capture()
	{
		glGetIntegerv( GL_VIEWPORT, viewport );
		//The program, both framebuffers (a host may keep its read and draw
		//bindings apart; binding GL_FRAMEBUFFER sets both), the renderbuffer
		//and the 2-D texture on every unit the passes bind: a host that finds
		//one of ours bound after we return -- deleted, after DeInitGL --
		//draws with it.
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_RENDERBUFFER_BINDING, &renderbuffer );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		for( int unit = 0; unit < kUnits; ++unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &texture2D[ unit ] );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glGetIntegerv( GL_BLEND_EQUATION_RGB, &blendEquationRGB );
		glGetIntegerv( GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer );
		glGetIntegerv( GL_PACK_ALIGNMENT, &packAlignment );
		glGetIntegerv( GL_PACK_ROW_LENGTH, &packRowLength );
		glGetIntegerv( GL_PACK_SKIP_PIXELS, &packSkipPixels );
		glGetIntegerv( GL_PACK_SKIP_ROWS, &packSkipRows );
		//The clear colour is state too, and the passes clear their buffers
		//with their own. A host that clears with its colour after we return
		//would otherwise clear to ours -- and an offline harness never sees
		//it, because it sets its own before every frame.
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		//FFGL promises the host hands over default state, but these three
		//would silently eat geometry if one did not: a depth test rejects
		//overlapping triangles at the same depth, culling drops the ones a
		//fold turns over, a scissor clips a pass. Off for our passes, and
		//put back as found.
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		blend = glIsEnabled( GL_BLEND );
		glGetIntegerv( GL_BLEND_SRC_RGB, &blendSrcRGB );
		glGetIntegerv( GL_BLEND_DST_RGB, &blendDstRGB );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &blendSrcAlpha );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &blendDstAlpha );
		programPointSize = glIsEnabled( GL_PROGRAM_POINT_SIZE );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		//A host that found colour writes off after us would draw nothing.
		glGetBooleanv( GL_COLOR_WRITEMASK, colourMask );
		//The zone grid and the kernels are uploaded from client memory: a
		//host's pixel-unpack buffer or row length would turn the pointer
		//into an offset into its buffer. Unbound for the upload, put back.
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &unpackRowLength );
		glGetIntegerv( GL_UNPACK_SKIP_PIXELS, &unpackSkipPixels );
		glGetIntegerv( GL_UNPACK_SKIP_ROWS, &unpackSkipRows );
	}

	void Restore() const
	{
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		if( depthTest )
			glEnable( GL_DEPTH_TEST );
		if( cullFace )
			glEnable( GL_CULL_FACE );
		if( scissorTest )
			glEnable( GL_SCISSOR_TEST );
		glBlendFuncSeparate( blendSrcRGB, blendDstRGB, blendSrcAlpha, blendDstAlpha );
		if( blend )
			glEnable( GL_BLEND );
		else
			glDisable( GL_BLEND );
		if( programPointSize )
			glEnable( GL_PROGRAM_POINT_SIZE );
		else
			glDisable( GL_PROGRAM_POINT_SIZE );
		//Put back the host's, not 0: a host that keeps a vertex array bound
		//across plugin calls would otherwise find it gone.
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glBindRenderbuffer( GL_RENDERBUFFER, static_cast< GLuint >( renderbuffer ) );
		for( int unit = kUnits - 1; unit >= 0; --unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( texture2D[ unit ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glBlendEquationSeparate( static_cast< GLenum >( blendEquationRGB ), static_cast< GLenum >( blendEquationAlpha ) );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, static_cast< GLuint >( packBuffer ) );
		glPixelStorei( GL_PACK_ALIGNMENT, packAlignment );
		glPixelStorei( GL_PACK_ROW_LENGTH, packRowLength );
		glPixelStorei( GL_PACK_SKIP_PIXELS, packSkipPixels );
		glPixelStorei( GL_PACK_SKIP_ROWS, packSkipRows );
		glColorMask( colourMask[ 0 ], colourMask[ 1 ], colourMask[ 2 ], colourMask[ 3 ] );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, unpackRowLength );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, unpackSkipPixels );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, unpackSkipRows );
	}
};

/// Capture on the way in, restore on the way out, whichever way out it is.
struct ScopedGLState
{
	SavedGLState saved;
	/// False: leave the state as the passes left it (the harness's negative
	/// control for --glstate; the plugin never clears it).
	bool restoreOnExit = true;

	ScopedGLState()
	{
		saved.Capture();
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );
		glBlendEquation( GL_FUNC_ADD );
	}
	~ScopedGLState()
	{
		if( restoreOnExit )
			saved.Restore();
	}

	ScopedGLState( const ScopedGLState& ) = delete;
	ScopedGLState& operator=( const ScopedGLState& ) = delete;
};

/// Unbind texture units 1 .. count-1 by hand, leaving unit 0 active.
///
/// Call it after the draw, inside the scope of a pass that binds THREE or
/// more units. Every `ffglex::Scoped2DTextureBinding` clears to 0 on exit on
/// whichever unit is active THEN, and every `ScopedSamplerActivation` sets
/// unit 0 on exit -- so unwinding three interleaved pairs clears unit 2, sets
/// unit 0, and then "clears unit 1" on unit 0. Unit 1 stays bound into the
/// host's context, and after DeInitGL it is a deleted texture. Two pairs
/// happen to unwind correctly, which is why the pattern looked safe.
inline void releaseTextureUnits( int count )
{
	for( int unit = count - 1; unit >= 1; --unit )
	{
		glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
		glBindTexture( GL_TEXTURE_2D, 0 );
	}
	glActiveTexture( GL_TEXTURE0 );
}

/// Unbind texture units 0 .. count-1 and leave unit 0 active. For a pass
/// that binds its units by hand -- the march and the composite bind up to
/// eight, far past what the scoped bindings can unwind (see above).
inline void unbindTextureUnits( int count )
{
	for( int unit = count - 1; unit >= 0; --unit )
	{
		glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
		glBindTexture( GL_TEXTURE_2D, 0 );
	}
}

/// Bind `texture` to `unit` by hand.
inline void bindUnit( int unit, GLuint texture )
{
	glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
	glBindTexture( GL_TEXTURE_2D, texture );
}

/// Multiplicative, dst x src: the needles' transmissions multiply.
inline void setMultiplyBlend()
{
	glEnable( GL_BLEND );
	glBlendFunc( GL_ZERO, GL_SRC_COLOR );
}

/// Premultiplied "over", for putting a finished image onto the output.
inline void setOverBlend()
{
	glEnable( GL_BLEND );
	glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );
}

} // namespace lithophane
