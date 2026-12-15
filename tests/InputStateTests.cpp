#include "Misli/Input/InputState.h"

#include <gtest/gtest.h>

namespace misli {
namespace {

TEST(InputState, StartsWithNothingPressed)
{
    const InputState input;
    EXPECT_FALSE(input.IsKeyDown(Keys::Space));
    EXPECT_FALSE(input.WasKeyPressed(Keys::Space));
    EXPECT_FALSE(input.IsMouseButtonDown(MouseButton::Left));
    EXPECT_EQ(input.Mouse(), (MousePosition{0, 0}));
}

TEST(InputState, KeyDownIsHeldAndPressedOnce)
{
    InputState input;
    input.SetKey(Keys::Space, true);
    EXPECT_TRUE(input.IsKeyDown(Keys::Space));
    EXPECT_TRUE(input.WasKeyPressed(Keys::Space));

    input.EndFrame();
    EXPECT_TRUE(input.IsKeyDown(Keys::Space));
    EXPECT_FALSE(input.WasKeyPressed(Keys::Space));
}

TEST(InputState, AutoRepeatIsNotANewPress)
{
    InputState input;
    input.SetKey(Keys::Of('w'), true);
    input.EndFrame();
    input.SetKey(Keys::Of('w'), true); // Windows repeats WM_KEYDOWN while held
    EXPECT_FALSE(input.WasKeyPressed(Keys::Of('W')));
}

TEST(InputState, KeyUpIsReleased)
{
    InputState input;
    input.SetKey(Keys::Escape, true);
    input.EndFrame();
    input.SetKey(Keys::Escape, false);
    EXPECT_FALSE(input.IsKeyDown(Keys::Escape));
    EXPECT_TRUE(input.WasKeyReleased(Keys::Escape));

    input.EndFrame();
    EXPECT_FALSE(input.WasKeyReleased(Keys::Escape));
}

TEST(InputState, QuickTapWithinOneFrameIsNotLost)
{
    InputState input;
    input.SetKey(Keys::Enter, true);
    input.SetKey(Keys::Enter, false);
    EXPECT_FALSE(input.IsKeyDown(Keys::Enter));
    EXPECT_TRUE(input.WasKeyPressed(Keys::Enter));
    EXPECT_TRUE(input.WasKeyReleased(Keys::Enter));
}

TEST(InputState, ReleaseAllReleasesHeldKeysAndButtons)
{
    InputState input;
    input.SetKey(Keys::Shift, true);
    input.SetMouseButton(MouseButton::Right, true);
    input.EndFrame();

    input.ReleaseAll();
    EXPECT_FALSE(input.IsKeyDown(Keys::Shift));
    EXPECT_TRUE(input.WasKeyReleased(Keys::Shift));
    EXPECT_FALSE(input.IsMouseButtonDown(MouseButton::Right));
    EXPECT_TRUE(input.WasMouseButtonReleased(MouseButton::Right));
    EXPECT_FALSE(input.WasKeyReleased(Keys::Space)); // was never down
}

TEST(InputState, MouseButtonsAndPosition)
{
    InputState input;
    input.SetMousePosition(320, 240);
    input.SetMouseButton(MouseButton::Middle, true);

    EXPECT_EQ(input.Mouse(), (MousePosition{320, 240}));
    EXPECT_TRUE(input.IsMouseButtonDown(MouseButton::Middle));
    EXPECT_TRUE(input.WasMouseButtonPressed(MouseButton::Middle));
    EXPECT_FALSE(input.IsMouseButtonDown(MouseButton::Left));
}

TEST(InputState, LetterKeyCodesMatchVirtualKeys)
{
    EXPECT_EQ(Keys::Of('a'), 0x41);
    EXPECT_EQ(Keys::Of('Z'), 0x5A);
    EXPECT_EQ(Keys::Of('7'), 0x37);
}

} // namespace
} // namespace misli
